#include <Arduino.h>

/*
   Electromagnetic pendulum controller
   ATtiny85

   Hardware
   --------
   PB0 / pin 5 = AIN0 comparator threshold (~0.1 V)
                 e.g. 1 MOhm to 3.3 V, 33 kOhm to GND

   PB3 / pin 2 = ADC3 + coil sensing + coil drive
                 PB3 -> 100..220 ohm -> ~1 kOhm coil -> GND

   Supply = 3.3 V

   Operation
   ---------
   1. Comparator watches coil while CPU sleeps in IDLE.
   2. Positive induction pulse rises above ~0.1 V.
   3. Comparator wakes CPU.
   4. ADC measures ADC3 / PB3.
   5. Track waveform until peak is found.
   6. When signal falls PEAK_DROP counts below peak:
        PB3 becomes OUTPUT HIGH.
   7. Drive coil for PULSE_LENGTH_US.
   8. PB3 returns to high impedance input.
   9. Power-down for ~125 ms dead time.
  10. Return to comparator sensing.
*/

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <avr/wdt.h>


// ============================================================
// USER SETTINGS
// ============================================================

// Comparator selection:
//   1 = External low-power comparator on PB4 (wakes from Power-down via PCINT4)
//   0 = Internal analog comparator on PB0/AIN0 + PB3/ADC3 (wakes from Idle)
#define USE_EXTERNAL_COMPARATOR 1

// External comparator polarity and pull-up (used when USE_EXTERNAL_COMPARATOR == 1)
//   EXT_COMP_ACTIVE_HIGH: 1 = PB4 goes HIGH when coil exceeds threshold
//                         0 = PB4 goes LOW when coil exceeds threshold
//   EXT_COMP_PULLUP:      1 = enable internal pull-up on PB4 (e.g. open-drain output)
//                         0 = no internal pull-up (push-pull output)
#define EXT_COMP_ACTIVE_HIGH 1
#define EXT_COMP_PULLUP      0

// How far ADC signal must fall from maximum
// before peak is considered passed.
const uint16_t PEAK_DROP = 5;

// Require this many consecutive samples below peak-drop.
// At ~125 kHz ADC clock (~120 us/sample), 14 samples is ~1.7 ms.
const uint8_t DROP_CONFIRM_SAMPLES = 4;

// Coil drive pulse duration in microseconds (used when AUTO_ADAPT_MODE == 0)
const unsigned int PULSE_LENGTH_US = 5000;

// Auto-adaption mode:
//   1 = Start at INITIAL_PULSE_US after idle, measure max peak over 2 swings,
//       then slowly reduce pulse length until max amplitude drops and lock.
//   0 = Fixed PULSE_LENGTH_US
#define AUTO_ADAPT_MODE 1

const unsigned int INITIAL_PULSE_US    = 5000; // Initial pulse length when pendulum starts
const unsigned int MIN_PULSE_US        = 500;  // Minimum allowed pulse length
const unsigned int PULSE_STEP_US       = 200;  // Step size for pulse adjustment
const uint8_t      WARMUP_SWINGS       = 8;    // Swings at full pulse before measuring baseline
const uint8_t      ADAPT_SETTLE_PAIRS  = 3;    // 2-swing pairs to wait between reduction steps
const uint16_t     ADAPT_DROP_COUNTS   = 5;    // ADC drop below baseline to stop reducing
const uint8_t      IDLE_TIMEOUT_8S     = 2;    // 8s WDT timeouts (~16s) before reset to initial

// Safety timeout while looking for a peak.
// At ~125 kHz ADC clock (~120 us/sample), 2500 samples is ~300 ms.
const uint16_t MAX_TRACK_SAMPLES = 2500;


// ============================================================
// PIN DEFINITIONS
// ============================================================

#define COIL_PIN        PB3     // physical pin 2, ADC3
#define THRESHOLD_PIN   PB0     // physical pin 5, AIN0 (internal comparator)
#define EXT_COMP_PIN    PB4     // physical pin 3, PCINT4 (external comparator)
#define DEBUG_PULSE_PIN PB1     // physical pin 6, debug copy of coil pulse


// ============================================================
// ADC CLOCK PRESCALER
// Target approximately 125 kHz ADC clock
// ============================================================

#if F_CPU <= 1000000UL

  // 1 MHz / 8 = 125 kHz
  #define ADC_PRESCALER_BITS (_BV(ADPS1) | _BV(ADPS0))

#elif F_CPU <= 8000000UL

  // 8 MHz / 64 = 125 kHz
  #define ADC_PRESCALER_BITS (_BV(ADPS2) | _BV(ADPS1))

#else

  // 16 MHz / 128 = 125 kHz
  #define ADC_PRESCALER_BITS (_BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0))

#endif


// ============================================================
// INTERRUPT FLAGS & AUTO-ADAPTION STATE
// ============================================================

volatile bool comparatorTriggered = false;
volatile bool watchdogTriggered   = false;

#if AUTO_ADAPT_MODE

enum AdaptState
{
  ADAPT_WARMUP,
  ADAPT_MEASURE_BASELINE,
  ADAPT_REDUCING,
  ADAPT_LOCKED
};

AdaptState   adaptState      = ADAPT_WARMUP;
unsigned int currentPulseUs  = INITIAL_PULSE_US;
uint16_t     baselineMaxPeak = 0;
uint16_t     pairFirstPeak   = 0;
uint8_t      pairSwingIndex  = 0;
uint8_t      warmupCount     = 0;
uint8_t      settlePairCount = 0;
bool         pendulumStopped = true;

void resetAdaption()
{
  adaptState      = ADAPT_WARMUP;
  currentPulseUs  = INITIAL_PULSE_US;
  baselineMaxPeak = 0;
  pairFirstPeak   = 0;
  pairSwingIndex  = 0;
  warmupCount     = 0;
  settlePairCount = 0;
}

void updateAdaption(uint16_t peak)
{
  if (adaptState == ADAPT_WARMUP)
  {
    warmupCount++;
    if (warmupCount >= WARMUP_SWINGS)
    {
      adaptState = ADAPT_MEASURE_BASELINE;
    }
    return;
  }

  if (pairSwingIndex == 0)
  {
    pairFirstPeak  = peak;
    pairSwingIndex = 1;
    return;
  }

  // Second swing of the pair: take max of forth and back swings
  uint16_t pairMax = (peak > pairFirstPeak) ? peak : pairFirstPeak;
  pairSwingIndex   = 0;

  if (adaptState == ADAPT_MEASURE_BASELINE)
  {
    baselineMaxPeak = pairMax;
    adaptState      = ADAPT_REDUCING;
    settlePairCount = 0;

    if (currentPulseUs > MIN_PULSE_US + PULSE_STEP_US)
    {
      currentPulseUs -= PULSE_STEP_US;
    }
    else
    {
      currentPulseUs = MIN_PULSE_US;
    }
    return;
  }

  if (adaptState == ADAPT_LOCKED)
  {
    // Safety recovery: if amplitude keeps dropping after locking, nudge pulse up
    uint16_t recoverDrop = ADAPT_DROP_COUNTS * 2;
    if ((baselineMaxPeak > recoverDrop) &&
        (pairMax <= (baselineMaxPeak - recoverDrop)))
    {
      if (currentPulseUs + PULSE_STEP_US <= INITIAL_PULSE_US)
      {
        currentPulseUs += PULSE_STEP_US;
      }
      else
      {
        currentPulseUs = INITIAL_PULSE_US;
      }
    }
    return;
  }

  // ADAPT_REDUCING: track highest amplitude seen while reducing
  if (pairMax > baselineMaxPeak)
  {
    baselineMaxPeak = pairMax;
  }

  // Stop reducing once max amplitude drops below baseline, and step back up 1 step
  if ((baselineMaxPeak > ADAPT_DROP_COUNTS) &&
      (pairMax <= (baselineMaxPeak - ADAPT_DROP_COUNTS)))
  {
    if (currentPulseUs + PULSE_STEP_US <= INITIAL_PULSE_US)
    {
      currentPulseUs += PULSE_STEP_US;
    }
    else
    {
      currentPulseUs = INITIAL_PULSE_US;
    }
    adaptState = ADAPT_LOCKED;
    return;
  }

  // Wait ADAPT_SETTLE_PAIRS between reductions so pendulum inertia can settle
  settlePairCount++;
  if (settlePairCount < ADAPT_SETTLE_PAIRS)
  {
    return;
  }
  settlePairCount = 0;

  if (currentPulseUs > MIN_PULSE_US + PULSE_STEP_US)
  {
    currentPulseUs -= PULSE_STEP_US;
  }
  else
  {
    currentPulseUs = MIN_PULSE_US;
    adaptState     = ADAPT_LOCKED;
  }
}

#endif

void setupWatchdog(uint8_t wdpBits)
{
  watchdogTriggered = false;

  wdt_reset();

  // Clear watchdog reset flag
  MCUSR &= ~_BV(WDRF);

  /*
     Timed watchdog configuration sequence
  */
  WDTCR = _BV(WDCE) | _BV(WDE);

  // Interrupt only
  WDTCR = _BV(WDIE) | wdpBits;
}


#if USE_EXTERNAL_COMPARATOR

// Pin change interrupt on PB4 (PCINT4)
ISR(PCINT0_vect)
{
  comparatorTriggered = true;

  // Disable further pin change interrupts until we are
  // ready to sleep again.
  GIMSK &= ~_BV(PCIE);
}

#else

// Comparator interrupt
ISR(ANA_COMP_vect)
{
  comparatorTriggered = true;

  // Disable further comparator interrupts until we are
  // ready to sleep again.
  ACSR &= ~_BV(ACIE);
}

#endif


// Watchdog interrupt
ISR(WDT_vect)
{
  watchdogTriggered = true;
}


// ============================================================
// ADC
// ============================================================

void enableADC()
{
  // Power up ADC peripheral
  PRR &= ~_BV(PRADC);

  // Comparator no longer needed while measuring
  ACSR = _BV(ACD);       // disable comparator

  // Do not use ADC multiplexer for comparator now
  ADCSRB &= ~_BV(ACME);

  /*
     ADC3 selected
     REFS = 000 -> VCC is ADC reference
     MUX = 0011 -> ADC3 / PB3
  */
  ADMUX = _BV(MUX1) | _BV(MUX0);

  // Enable ADC
  ADCSRA =
      _BV(ADEN) |
      ADC_PRESCALER_BITS;

  // Discard first conversion after power-up/ADEN (25-cycle settling)
  ADCSRA |= _BV(ADSC);
  while (ADCSRA & _BV(ADSC))
  {
  }
  (void)ADC;
}


void disableADC()
{
  ADCSRA &= ~_BV(ADEN);
  PRR |= _BV(PRADC);
}


uint16_t readADC()
{
  // Start conversion
  ADCSRA |= _BV(ADSC);

  // Wait until conversion finished
  while (ADCSRA & _BV(ADSC))
  {
  }

  return ADC;
}


#if USE_EXTERNAL_COMPARATOR

// ============================================================
// EXTERNAL COMPARATOR CONFIGURATION (PB4 / PCINT4)
// ============================================================

static inline bool isExternalComparatorActive()
{
#if EXT_COMP_ACTIVE_HIGH
  return (PINB & _BV(EXT_COMP_PIN)) != 0;
#else
  return (PINB & _BV(EXT_COMP_PIN)) == 0;
#endif
}


void prepareComparator()
{
  // PB3 must be high impedance for induction sensing
  DDRB  &= ~_BV(COIL_PIN);
  PORTB &= ~_BV(COIL_PIN);     // no pull-up

  // PB4 as digital input from external comparator
  DDRB &= ~_BV(EXT_COMP_PIN);
#if EXT_COMP_PULLUP
  PORTB |= _BV(EXT_COMP_PIN);
#else
  PORTB &= ~_BV(EXT_COMP_PIN);
#endif

  // Keep internal analog comparator and ADC powered down
  ACSR = _BV(ACD);
  ADCSRA &= ~_BV(ADEN);
  PRR |= _BV(PRADC);
}


// ============================================================
// WAIT FOR INDUCTION PULSE (POWER-DOWN + PCINT4 WAKEUP)
// ============================================================

void waitForInduction()
{
  uint8_t idleTimeouts = 0;

  while (true)
  {
    comparatorTriggered = false;
    watchdogTriggered   = false;

    cli();

    prepareComparator();

    /*
       If the external comparator output is already active,
       do not sleep; immediately proceed to ADC measurement.
    */
    if (isExternalComparatorActive())
    {
#if AUTO_ADAPT_MODE
      pendulumStopped = false;
#endif
      sei();
      return;
    }

#if AUTO_ADAPT_MODE
    // While running, arm 8s WDT to detect when pendulum stops
    if (!pendulumStopped)
    {
      setupWatchdog(_BV(WDP3) | _BV(WDP0));
    }
#endif

    // Enable pin change interrupt on PB4 (PCINT4) and clear pending flag
    PCMSK  = _BV(PCINT4);
    GIFR   = _BV(PCIF);
    GIMSK |= _BV(PCIE);

    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();

    /*
       Standard atomic sleep sequence.
       External comparator transition on PB4 wakes CPU from Power-down.
    */
    sei();
    sleep_cpu();

    sleep_disable();

    // Disable pin change interrupt and idle watchdog
    GIMSK &= ~_BV(PCIE);
    wdt_disable();

    if (comparatorTriggered)
    {
#if AUTO_ADAPT_MODE
      pendulumStopped = false;
#endif
      return;
    }

#if AUTO_ADAPT_MODE
    if (watchdogTriggered && !pendulumStopped)
    {
      idleTimeouts++;
      if (idleTimeouts >= IDLE_TIMEOUT_8S)
      {
        pendulumStopped = true;
        resetAdaption();
      }
    }
#endif
  }
}

#else

// ============================================================
// INTERNAL COMPARATOR CONFIGURATION
// ============================================================

void prepareComparator()
{
  // PB3 must be high impedance for induction sensing
  DDRB &= ~_BV(COIL_PIN);
  PORTB &= ~_BV(COIL_PIN);     // no pull-up

  // ADC must be OFF to use ADC mux as comparator input
  ADCSRA &= ~_BV(ADEN);

  /*
     IMPORTANT:
     PRADC must NOT be set here.
     The ADC itself is disabled via ADEN, but the ADC peripheral
     must remain powered because the comparator uses its mux.
  */
  PRR &= ~_BV(PRADC);

  /*
     Select ADC3 / PB3 in ADC multiplexer.

     REFS = 000 = VCC reference
     MUX  = 0011 = ADC3
  */
  ADMUX = _BV(MUX1) | _BV(MUX0);

  /*
     ACME = 1:
     ADC multiplexer output replaces comparator AIN1 input.

     Therefore comparator inputs are:

        + input = PB0 / AIN0 = ~0.1 V reference
        - input = PB3 / ADC3 = coil voltage

     At rest:
        threshold > coil voltage
        comparator output ACO = HIGH

     As positive coil pulse rises above threshold:
        comparator output goes HIGH -> LOW

     Therefore use FALLING EDGE interrupt.
  */
  ADCSRB |= _BV(ACME);

  /*
     Comparator:
       ACD   = 0   comparator ON
       ACBG  = 0   use AIN0, not internal reference
       ACIE  = 0   enable later
       ACIS1 = 1
       ACIS0 = 0   falling edge

     Writing 1 to ACI clears any old interrupt flag.
  */
  ACSR =
      _BV(ACI) |
      _BV(ACIS1);
}


// ============================================================
// WAIT FOR INDUCTION PULSE
// ============================================================

void waitForInduction()
{
  uint8_t idleTimeouts = 0;

  while (true)
  {
    comparatorTriggered = false;
    watchdogTriggered   = false;

    cli();

    prepareComparator();

    /*
       If the coil is already above the threshold,
       comparator output ACO is already LOW.

       In that case do not sleep; immediately proceed
       to ADC measurement.
    */
    if (!(ACSR & _BV(ACO)))
    {
#if AUTO_ADAPT_MODE
      pendulumStopped = false;
#endif
      sei();
      return;
    }

#if AUTO_ADAPT_MODE
    // While running, arm 8s WDT to detect when pendulum stops
    if (!pendulumStopped)
    {
      setupWatchdog(_BV(WDP3) | _BV(WDP0));
    }
#endif

    /*
       Enable comparator interrupt without accidentally
       clearing a comparator event that may have happened
       since the ACO test.
    */
    ACSR = (ACSR & ~_BV(ACI)) | _BV(ACIE);

    set_sleep_mode(SLEEP_MODE_IDLE);
    sleep_enable();

    /*
       Standard atomic sleep sequence.
       Comparator interrupt will wake the CPU.
    */
    sei();
    sleep_cpu();

    sleep_disable();

    // Disable comparator interrupt and idle watchdog
    ACSR &= ~_BV(ACIE);
    wdt_disable();

    if (comparatorTriggered)
    {
#if AUTO_ADAPT_MODE
      pendulumStopped = false;
#endif
      return;
    }

#if AUTO_ADAPT_MODE
    if (watchdogTriggered && !pendulumStopped)
    {
      idleTimeouts++;
      if (idleTimeouts >= IDLE_TIMEOUT_8S)
      {
        pendulumStopped = true;
        resetAdaption();
      }
    }
#endif
  }
}

#endif


// ============================================================
// MEASURE INDUCTION WAVEFORM AND FIND PEAK
// ============================================================

bool findPeak(uint16_t *peakOut)
{
  enableADC();

  uint16_t peak = 0;
  uint8_t dropCount = 0;

  for (uint16_t sample = 0;
       sample < MAX_TRACK_SAMPLES;
       sample++)
  {
    uint16_t value = readADC();

    // New maximum
    if (value > peak)
    {
      peak = value;
      dropCount = 0;
    }

    else
    {
      // Has the waveform dropped sufficiently below the peak?
      if ((peak > PEAK_DROP) &&
          (value <= (peak - PEAK_DROP)))
      {
        dropCount++;

        // Require more than one low sample to reject noise
        if (dropCount >= DROP_CONFIRM_SAMPLES)
        {
          disableADC();
          if (peakOut)
          {
            *peakOut = peak;
          }
          return true;
        }
      }
      else
      {
        dropCount = 0;
      }
    }
  }

  // Timed out without a clean peak
  disableADC();
  return false;
}


// ============================================================
// DRIVE COIL
// ============================================================

void pulseCoil(unsigned int pulseUs)
{
  // ADC must be off before turning PB3 into digital output
  disableADC();

  // Comparator off
  ACSR = _BV(ACD);

  /*
     Set PORT HIGH first, then enable output driver.
     This avoids a brief LOW glitch.
  */
  PORTB |= _BV(COIL_PIN) | _BV(DEBUG_PULSE_PIN);
  DDRB  |= _BV(COIL_PIN);

  // Actual magnetic kick
  delayMicroseconds(pulseUs);

  /*
     Return immediately to high impedance.

     First disable output driver,
     then remove pull-up.
  */
  DDRB  &= ~_BV(COIL_PIN);
  PORTB &= ~(_BV(COIL_PIN) | _BV(DEBUG_PULSE_PIN));
}


// ============================================================
// WATCHDOG DEAD-TIME
// ============================================================

void deadTimeSleep()
{
  // Comparator off
  ACSR = _BV(ACD);

  // ADC off
  ADCSRA &= ~_BV(ADEN);

  /*
     During dead time the comparator isn't required,
     so now we CAN shut down the ADC circuitry as well.
  */
  PRR |=
      _BV(PRADC) |
      _BV(PRTIM0) |
      _BV(PRTIM1) |
      _BV(PRUSI);

  cli();

  // Interrupt only, approximately 125 ms (WDP3..0 = 0011)
  setupWatchdog(_BV(WDP1) | _BV(WDP0));

  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();

  sei();
  sleep_cpu();

  // Watchdog wakes us here
  sleep_disable();

  // Stop watchdog
  wdt_disable();

#if !USE_EXTERNAL_COMPARATOR
  /*
     Re-enable ADC peripheral circuitry because the
     comparator multiplexer needs it.
  */
  PRR &= ~_BV(PRADC);
#endif
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  cli();

  // Disable watchdog in case it survived a previous reset
  MCUSR &= ~_BV(WDRF);
  wdt_disable();


  // Coil starts disconnected / high impedance
  DDRB  &= ~_BV(COIL_PIN);
  PORTB &= ~_BV(COIL_PIN);

  // Debug pulse output on PB1 (starts LOW)
  DDRB  |= _BV(DEBUG_PULSE_PIN);
  PORTB &= ~_BV(DEBUG_PULSE_PIN);


#if USE_EXTERNAL_COMPARATOR
  /*
     Disable all unused peripherals including ADC (PRADC).
     enableADC() will re-enable ADC when measuring the peak.
  */
  PRR =
      _BV(PRADC) |
      _BV(PRTIM0) |
      _BV(PRTIM1) |
      _BV(PRUSI);

  /*
     Disable digital input buffer on PB3 (ADC3) only.
     Keep PB4 digital input buffer enabled for PCINT4.
  */
  DIDR0 = _BV(ADC3D);
#else
  // Threshold input PB0
  DDRB  &= ~_BV(THRESHOLD_PIN);
  PORTB &= ~_BV(THRESHOLD_PIN);


  /*
     Disable unused peripherals.

     DO NOT set PRADC here because the analog comparator
     needs the ADC mux when ACME is used.
  */
  PRR =
      _BV(PRTIM0) |
      _BV(PRTIM1) |
      _BV(PRUSI);


  /*
     Disable digital input buffers on analog pins.
     This reduces power consumption.

     This does NOT prevent PB3 from later being used
     as a digital OUTPUT.
  */
  DIDR0 =
      _BV(AIN0D) |
      _BV(ADC3D);
#endif


  prepareComparator();

  sei();
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop()
{
  // ----------------------------------------------------------
  // 1. Sleep until positive leaving induction pulse
  // ----------------------------------------------------------

  waitForInduction();


  // ----------------------------------------------------------
  // 2. Measure waveform and detect its maximum
  // ----------------------------------------------------------

  uint16_t peak = 0;
  bool peakFound = findPeak(&peak);


  // ----------------------------------------------------------
  // 3. Push pendulum just after induction peak
  // ----------------------------------------------------------

  if (peakFound)
  {
#if AUTO_ADAPT_MODE
    pulseCoil(currentPulseUs);
    updateAdaption(peak);
#else
    pulseCoil(PULSE_LENGTH_US);
#endif
  }


  // ----------------------------------------------------------
  // 4. Ignore coil / magnet for ~125 ms
  //    while using very low-power Power-down sleep
  // ----------------------------------------------------------

  deadTimeSleep();


  // Then loop back to comparator sensing
}
