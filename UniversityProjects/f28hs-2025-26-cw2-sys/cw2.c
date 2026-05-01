#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <math.h>
#include <assert.h>

#include "cw2-config.h"
#include "cw2-aux.h"
#include "lcd-binary.h"
#include "lcd-fcts.h"
#include <ctype.h>
#define pinLED 26
#define pinLED2 5
#define pinButton 19


/* global variables */
static  int digits = DIGITS; // number of possible values at each position in the sequence
static  int seqlen = SEQL;   // length of the sequence
static int* theSeq = NULL;   // SECRET sequence

// base address of GPIO memory
volatile unsigned int gpiobase ;
volatile uint32_t *gpio ;
volatile uint32_t *i2c = NULL;

static int timed_out = 0;   // flag to be set in signal handler for interval times

/* --------------------------------------------------------------------------- */

/* external prototypes */
extern int hamming(const int *x, const int *y, int n);
/* *****************************************************************************
   HINT: use this CPP flag to select between a C and an Asm implementation 
         of the Hamming distance.
 ***************************************************************************** */

#ifdef HAMM_ASM
// prototype for the Assembler fct; only needed for an Asm implementation
int hamming(const int *x, const int *y, int seqlen);
#endif

/* --------------------------------------------------------------------------- */
// Timers and signal handlers
// time-stamps for use in signal handlers
// static uint64_t startT, stopT;

/* Get a timestamp in micro-seconds */
uint64_t timeInMicroseconds(void){
  struct timeval tv;
  gettimeofday (&tv, NULL);
  return (uint64_t)tv.tv_sec * (uint64_t)1000000 + (uint64_t)tv.tv_usec; // in us
}

/* This should be a signal handler for signals issued by the interval timer. */
void timer_handler (int signum)
{
  timed_out = 1;
}

/* Initialise the interval timer here. */
void initITimer(uint64_t timeout){
  struct itimerval it;
  it.it_value.tv_sec = timeout / 1000000;
  it.it_value.tv_usec = timeout % 1000000;
  it.it_interval.tv_sec = 0;
  it.it_interval.tv_usec = 0;
  
  setitimer(ITIMER_REAL, &it, NULL);
  signal(SIGALRM, timer_handler);

}

/* --------------------------------------------------------------------------- */
/* Helper functions for the main app */

/* Initialise the secret sequence of values (of length seqlen) 
   Uses global variables: @seqlen@ for length of sequence, @digits@ for the possible number of values */
void initSeq(int seqlen, int digits) {
  unsigned long value, r;

  if (theSeq==NULL) {
    theSeq = calloc(seqlen, sizeof(int));
    if (theSeq==NULL) {
      failure(true, "calloc failed");
    }
  }

  srand((unsigned int)time(NULL));
  for (int i=0; i<seqlen; i++) {
    r = rand();
    value = (r % digits) + 1;
    theSeq[i] = value;
  }
}

/* Show given sequence @seq@ of length @seqlen@ on the terminal. */
void showSeq(const int *seq, int seqlen) {
  printf("Contents of the sequence (of length %d): ", seqlen);
  for (int i=0; i<seqlen; i++) {
    printf(" %d", seq[i]);
  }
  printf("\n");
}

/* Parse an integer value @val@ as a list of digits, and put them into @seq@ 
   Needed for processing command-line with options -s or -u                  */
void readSeq(int *seq, int seqlen, int val) {
  char valStr[32];
  int i;
  size_t strLen;

  snprintf(valStr, sizeof(valStr), "%d", val);
  strLen = strlen(valStr);
  
  for (i = 0; i < seqlen && i < (int)strLen; i++) {
    seq[i] = valStr[i] - '0';
      if (seq[i] < 1 || seq[i] > digits) {
          seq[i] = 1;
      }
  }

  // pad with 1 values if necessary
  for (; i < seqlen; i++) {
      seq[i] = 1;
  }
}

/* --------------------------------------------------------------------------- */
/* Interface fcts on top of the low-level pin I/O code                         */

/* Blink @led@ @c@ times*/
void blinkN(volatile uint32_t *gpio, int led, int c) { 
  pin_mode(gpio, led, 1);
  printf("DEBUG: blinkN called for pin %d, count %d\n", led, c);
  for (int i = 0; i < c; i++) {
    digital_write(gpio, led, 1);
    usleep(500000);
    digital_write(gpio, led, 0);
    usleep(500000);
  }
}

/* Turning LED on/off is just a call to low-level fct digital_write() */
static inline
void write_LED(volatile uint32_t *gpio, int pin, int value) {
  digital_write (gpio, pin, value);
}


//C ver for testing
#ifndef HAMM_ASM
int hamming(const int *x, const int *y, int seqlen) {
  int distance = 0;
  for (int i = 0; i < seqlen; i++) {
    if (x[i] != y[i]) distance++;
  }
  return distance;
  fprintf(stderr, "hamming: still needs to be implemented\n");
}
#endif

/* Show the Hamming distance (of @seq1@ and @seq2@) in @code@ on the terminal. */
void showHamm(int code, const int *seq1, const int *seq2) {
  printf("Hamming distance: %d\n", code);
  printf("Comparison: ");
  for (int i = 0; i < seqlen; i++) {
    if (seq1[i] == seq2[i]) printf("."); 
    else printf("X"); 
  }
  printf("\n");
}

/* * Generates the next lexicographical combination for the PIN sequence.
   * Acts like an odometer: increments the last digit, or wraps to 1 and 
   * carries over to the next position if 'digits' is reached.
   * Supports arbitrary sequence length (Task 3 & 5). 
*/
static inline
void incseq(int *seq, int seqlen,  int digits){
  for (int i = seqlen - 1; i >= 0; i--) {
        if (seq[i] < digits) {
            //if digit<max, increase and exit
            seq[i]++;
            return; 
        }
        seq[i] = 1;
   }     
        
}

/* --------------------------------------------------------------------------- */

/* * TASK 5: Secret PIN Verification (The "Expensive" Check)
   * This function simulates a real-world security check. 
   * It is called ONLY after the Hamming distance filter passes.
*/
    
int submits = 0;
int submit_PIN(int *attSeq, int seqlen, int submitDelay) {
  if (submitDelay > 0) usleep(submitDelay);
    for (int i = 0; i < seqlen; i++) {
        if (attSeq[i] != theSeq[i]) return 0;
    }
    return 1; //success!
 } 
 
/* *TASK 1: Greetings
   * Defined OUTSIDE main - this is a separate function, called from main.
   * Surname: NAILA
   * N -> consonant -> RED LED
   * A -> vowel     -> GREEN LED
   * I -> vowel     -> GREEN LED
   * L -> consonant -> RED LED
   * A -> vowel     -> GREEN LED
   *pinLED = p1
   *pinLED2 = p2
*/
  void greetings(volatile uint32_t *gpio, volatile uint32_t *i2c,
  int p1, int p2)
  {
  const char *surname = "NAILA";  /* <-- first 5 letters of YOUR surname */
  char display[6] = {0};
  //memset(lcd_str, ' ', 16);
  //lcd_str[16] = '\0';


for (int i = 0; surname[i] != '\0' && i < 5; i++) {
    char c = surname[i]; /* to lowercase */
    char cl = (c >= 'A' && c <= 'Z') ? c + 32 : c;
    display[i] = c;
    lcd_string(i2c, display, LCD_LINE_1);
    
    if (cl =='a'||cl =='e'||cl =='i'||cl =='o'||cl =='u') {
        blinkN(gpio, p1, 1);
    } else {
        blinkN(gpio, p2, 1);
    }
    usleep(200000);
  }
  lcd_string(i2c, surname, LCD_LINE_1);
  delay(2000);
}

/* +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */

int main(int argc, char **argv){
  int found = 0, code = 0, refCode = 0;

  // use these to count: number of comparisons in total, found after how many attempts, total number of submits
  int attempts = 0, found_at = 0; 
  int *attemptSeq = NULL, *refSeq = NULL; 
  double startTime, stopTime;
  int   fd ;

  //Command-line options
  bool opt_e = false, opt_l = false;
  int opt_m = 0, opt_n = 0, opt_S = 0, opt_s = 0, opt_r = 0;
  // variables derived from command line options
  bool verbose = false, help = false, debug = false, unit_test = false;
  int submitDelay = SUBMIT_DELAY;
  
  // -------------------------------------------------------

  /* Command-Line Argument Parsing */
  /* This section handles program configuration via flags (e.g., -n for length, -m for digits).
     It uses the standard 'getopt' library to parse arguments from argv. */
  { 
    int opt;
    while ((opt = getopt(argc, argv, "hvdeluS:s:r:m:n:")) != -1) {
      switch (opt) {
      case 'v':
	verbose = true;
	break;
      case 'h':
	help = true;
	break;
      case 'd':
	debug = true;
	break;
      case 'e':
	opt_e = true;
	break;
      case 'l': // LCD test only
	opt_l = true;
	break;
      case 'u':
	unit_test = true;
	break;
      case 'S':
	opt_S = atoi(optarg);
	submitDelay = opt_S;
	break;
      case 's':
	opt_s = atoi(optarg); 
	break;
      case 'r':
	opt_r = atoi(optarg); 
	break;
      case 'm':
	opt_m = atoi(optarg);
	digits = opt_m;
	break;
      case 'n':
	opt_n = atoi(optarg);
	seqlen = opt_n;
	break;
      default: /* '?' */
	fprintf(stderr, "Usage: %s [-h] [-v] [-d] [-e] [-m <maxval> ] [-n <seqlen>] [-u <seq1> <seq2>] [-s <secret seq>] [-r <reference seq>]  \n", argv[0]);
	exit(EXIT_FAILURE);
      }
    }
  }

  if (help) {
    fprintf(stderr, "pinCrack program, running on a Raspberry Pi, with connected LED, button and LCD display\n"); 
    fprintf(stderr, "Use the button for input of numbers. The LCD display will show the matches with the secret sequence.\n"); 
    fprintf(stderr, "For full specification of the program see: https://www.macs.hw.ac.uk/~hwloidl/Courses/F28HS/F28HS_CW2_2026.pdf\n"); 
    fprintf(stderr, "Usage: %s [-h] [-v] [-d] [-e] [-u <seq1> <seq2>] [-s <secret seq>] [-r <reference seq>]  \n", argv[0]);
    exit(EXIT_SUCCESS);
  }

  if (verbose) {
    printf("Settings for running the program\n");
    printf("Verbose is %s\n", (verbose ? "ON" : "OFF"));
    printf("Debug is %s\n", (debug ? "ON" : "OFF"));
    printf("Unittest is %s\n", (unit_test ? "ON" : "OFF"));
    printf("Exhaustive search is %s\n", (opt_e ? "ON" : "OFF"));
    printf("Submit delay is %d\n", submitDelay);
    if (opt_s)  printf("Secret sequence set to %d\n", opt_s);
    if (opt_r)  printf("Reference sequence set to %d\n", opt_r);
  }

  if (verbose) {
    printf("Hint: remember to compute the Hamming distance in each iteration and assign it to variable code; current (unused) value: %d\n", code);
    printf("Code style requirement: collect the values of the input sequence in the variable attemptSeq; current (unused) value: %p\n", attemptSeq);
  }  

  
  if (opt_s) { // if -s option is given, use the sequence as SECRET sequence
    if (theSeq==NULL) {
      theSeq = calloc(seqlen, sizeof(int));
      if (theSeq==NULL) {
        failure(true, "calloc failed");
      }
    }
    readSeq(theSeq, seqlen, opt_s);
    if (verbose) {
      fprintf(stderr, "Running program with secret sequence:\n");
      showSeq(theSeq,seqlen);
    }
  }
  
  if (opt_r) { // if -r option is given, use the sequence as REFERENCE sequence
    if (refSeq==NULL) {
      refSeq = calloc(seqlen, sizeof(int));
      if (refSeq==NULL) {
        failure(true, "calloc failed");
      }
    }
    readSeq(refSeq, seqlen, opt_r);
    if (verbose) {
      fprintf(stderr, "Running program with reference sequence:\n");
      showSeq(refSeq,seqlen);
    }
  }
  
  /* --------------------------------------------------------------------------- */
  /* Configuration of the LCD display */
  int bits, rows, cols ;

  // hard-coded: 16x2 display, using a 4-bit connection
  bits = 4; 
  cols = 16; 
  rows = 2; 

  printf ("Raspberry Pi configuration: red LED: %d; green LED: %d; button: %d\n", pinLED2, pinLED, pinButton) ;
  printf ("Raspberry Pi LCD driver for a %dx%d display (%d-bit wiring) \n", cols, rows, bits) ;

  /* --------------------------------------------------------------------------- */
  /* Check for root priveleges (needed for controlling LEDs etc) */

  if (geteuid () != 0) {
    fprintf (stderr, "setup: Must be root. (Did you forget sudo?)\n") ;
    exit(EXIT_FAILURE);
  }
  

  // RPi4
  gpiobase = 0xFE200000 ;

  // -----------------------------------------------------------------------------
  // memory mapping 
  // Open the master /dev/memory device

  if ((fd = open ("/dev/mem", O_RDWR | O_SYNC | O_CLOEXEC) ) < 0)
    return failure (false, "setup: Unable to open /dev/mem: %s\n", strerror (errno)) ;

  // GPIO:
  gpio = mmap(0, BLOCK_SIZE, PROT_READ|PROT_WRITE, MAP_SHARED, fd, gpiobase) ;
  if (gpio == MAP_FAILED)
    return failure (false, "setup: mmap (GPIO) failed: %s\n", strerror (errno)) ;
    
   //mapping i2c for lcd
   unsigned int i2cbase = 0xFE804000;
   i2c = mmap(0, BLOCK_SIZE, PROT_READ|PROT_WRITE, MAP_SHARED, fd, i2cbase);
   if (i2c == MAP_FAILED)
    return failure (false, "setup: mmap (I2C) failed: %s\n", strerror (errno));

  // Initialize LCD hardware
  lcd_init(i2c); 
  usleep(50000); 
  lcd_byte(i2c, 0x01, LCD_CMD); 
  usleep(2000);

  /* GPIO Pin Configuration 
   * Mode 1 = Output (LEDs), Mode 0 = Input (Button).
  */
  pin_mode(gpio, pinLED, 1);   // green LED 
  pin_mode(gpio, pinLED2, 1);  // red LED    
  pin_mode(gpio, pinButton, 0); // button

  
  printf("DEBUG: Switching both LEDs ON for 5 seconds...\n");
  digital_write(gpio, pinLED, 1);
  digital_write(gpio, pinLED2, 1);
  printf("CHECK NOW: Are both LEDs on?\n");
  usleep(5000000); 
  
  digital_write(gpio, pinLED, 0); 
  digital_write(gpio, pinLED2, 0);

  
  
  
  if (opt_l) { 
    exit(2);
  }
  
  // -----------------------------------------------------------------------------
  // App initialisation
  
  /* Initialise the secret sequence */
  if (!opt_s)  initSeq(seqlen, digits);

  /* Use the debugging option like this for extra messages */
  if (debug) {
    printf("Secret sequence is: ");
    showSeq(theSeq,seqlen);
  }

  // -----------------------------------------------------------------------------
  // Unit testing: check the Hamming distance between two given sequences

  if (unit_test) { // unit test: just print the Hamming distance

    if (!opt_r) {
      fprintf(stderr, "Need to use both -s and -r for unit testing (with -u)\n");
      exit(EXIT_FAILURE);
    }

    // output to screen
    refCode = hamming(theSeq, refSeq, seqlen);
    showSeq(theSeq,seqlen);
    showSeq(refSeq,seqlen);
    showHamm(refCode, theSeq, refSeq); 
    exit(EXIT_SUCCESS);
  }  

  
  greetings(gpio, i2c, pinLED, pinLED2);
  waitForEnter () ; 

  /* +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* PHASE 1: sequence input(Task 2)                                                */
  /* This part captures the PIN from the physical button using an interval timer.  */
  /* +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  
  attemptSeq = calloc(seqlen, sizeof(int)); //Dynamic memory for user input
  
  for (int i=0; i<seqlen; i++) {
      int count = 0;
      timed_out = 0;  // Reset global flag from the signal handler
      
      blinkN(gpio, pinLED2, 1); //RED blink: Ready for next digit
      printf("Enter digit %d: press button, then wait for timeout...\n", i + 1);
      
      initITimer(5000000); 

      while (!timed_out) {
          if (read_button(gpio, pinButton)) {
              count++; // Register a button press
              
              // Visual Feedback: Green LED stays ON while button is held
              digital_write(gpio, pinLED, 1);
              
              usleep(200000);
              
              while(read_button(gpio, pinButton)); // Wait for button release
              digital_write(gpio, pinLED, 0);
              usleep(300000);
             
              
              initITimer(2000000);
          }
      }
      
      // Store the result (default to 1 if no presses occurred)
      attemptSeq[i] = (count > 0) ? count : 1;
      
      // GREEN blinks: Confirm the number we just registered
      blinkN(gpio, pinLED, attemptSeq[i]);
      
  }
     blinkN(gpio, pinLED2, 2); // Double RED blink: Input sequence complete!
     
    
    /* +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
    /* PHASE 2: Optimized PIN Cracking (Task 5)                                      */
    /* Uses the Hamming distance from the user input as a "fast filter" to find PIN. */
    /* +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
    
    //C ver -- for TAsk 4
    printf("--------------------- \n");
    printf(">> Version %d: %s with %d digits and %d sequence length\n", VERSION, VERSION_STR, digits, seqlen);
#ifdef HAMM_ASM
    printf(">> HAMM_ASM version: Hamming distance in ARM Assembler\n");
#else
    printf(">> Hamming in C version\n");
#endif
    printf("--------------------- \n");

    if (debug) {
      printf("Debug mode\nThe secret sequence is:");
      showSeq(theSeq,seqlen);
    }

    // calculate z total range of possible sequences
    unsigned long bound = powl(digits, seqlen);

    // time of z hack
    startTime = clock();

    // choose input source: button or ref
    int *input = (opt_r) ? refSeq : attemptSeq;
    
    if (input == NULL) {
       printf("No input sequence provided!\n");
    } else {
        // 2. calculate Hamming distance, between input and secret
        code = hamming(theSeq, input, seqlen);
        showHamm(code, theSeq, input);

        // 3. if code incorrect(distance 0)
        if (code == 0) {
            found = 1;
            found_at = 1; // found in first try
            printf("Success! Correct sequence entered.\n");
            blinkN(gpio, pinLED, 3); // green blink 3 times
        } 

        // 4. if code incorrect , launch "hack" (submit_PIN)
        else {
            printf("Incorrect. Distance is %d. Starting crack...\n", code);
            
            int *searchSeq = calloc(seqlen, sizeof(int));
            for (int i = 0; i < seqlen; i++) searchSeq[i] = 1;  //


            // 'powl' for TASK 5
            unsigned long total_combinations = powl(digits, seqlen);
            for (unsigned long i = 0; i < total_combinations; i++) { // try all combos (0 to bound)
                attempts++;  // count all attempts
                
                //FILTER CHECK: compare current combination with what user entered
                if (hamming(input, searchSeq, seqlen) == code) {
                    submits++; //count only those that passed the hamming filter
                    if (submit_PIN(searchSeq, seqlen, submitDelay)) {
                        found = 1;
                        found_at = attempts;
                        // save correct PIN
                        for(int j=0; j<seqlen; j++) input[j] = searchSeq[j];
                        break; 
                    }
                }
                //move to z next combination  [1,1,1] -> [1,1,2]
                incseq(searchSeq, seqlen, digits);
            }
            free(searchSeq);
        }
    }

    stopTime = clock();

    printf("Runtime; %f secs\n", (stopTime-startTime)/CLOCKS_PER_SEC);
    printf("Sequence %s\n", found ? "found" : "not found");
    printf("%s search finished for %d digits and %d seqlen (expect %ld):\n%d attempts (found at %d i.e. %.2f %%), %d submits\n",
	 (opt_e ? "Exhaustive" : "Non-exhaustive"), digits, seqlen, bound, attempts, found_at, (float)found_at / ((float)bound / 100.0), submits);
    printf("Secret sequence was: ");
    showSeq(theSeq,seqlen);

  
  
  lcd_byte(i2c, 0x01, LCD_CMD); 
  usleep(2000);
  
  if (found) {
      lcd_string(i2c, "ACCESS GRANTED", 0x80);
      lcd_string(i2c, "PIN UNLOCKED", 0xC0);
  } else {
      lcd_string(i2c, "ACCESS DENIED", 0x80);
      lcd_string(i2c, "SYSTEM LOCKED", 0xC0);
  }


  // cleanup
  free(theSeq);
  if (refSeq) {
      free(refSeq);
      refSeq = NULL; 
  }
  if (attemptSeq) {
      free(attemptSeq);
      attemptSeq = NULL;
  }

 return 0;
}
