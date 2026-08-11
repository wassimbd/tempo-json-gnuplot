#include <tap.h>

#include <limits.h>

#include "datetime.h"
#include "timeseries.h"

/**
 * Helper: initialize a safe domain for deletion and for duration/interpolation.
 */
static void set_domain(struct Timeseries* ts,
                       int y,
                       int m,
                       int d,
                       int h,
                       int min,
                       int s) {
  datetime_initialize(&ts->start_datetime, y, m, d, h, min, s);
  ts->last_datetime = datetime_copy(&ts->start_datetime);
}

void test_timeseries_initialize(void) {
  diag("Testing timeseries_initialize");

  struct Timeseries ts;
  timeseries_initialize(&ts);

  // initialize() doesn't set start/last; make delete safe
  set_domain(&ts, 2025, 11, 1, 9, 0, 0);

  cmp_ok((int)ts.size, "==", 0, "A new timeseries has size 0");
  cmp_ok((int)ts.capacity, "==", 1, "A new timeseries starts with capacity 1");
  ok(ts.offsets != NULL, "Offsets array is allocated");
  ok(ts.values != NULL, "Values array is allocated");

  timeseries_delete(&ts);
}

void test_timeseries_add_observation_inserts_sorted(void) {
  diag("Testing timeseries_add_observation (sorted insertion)");

  struct Timeseries ts;
  timeseries_initialize(&ts);
  set_domain(&ts, 2025, 11, 1, 9, 0, 0);

  timeseries_add_observation(&ts, 10, 100);
  timeseries_add_observation(&ts, 5, 50);

  cmp_ok((int)ts.size, "==", 2, "Adding 2 different offsets increases size to 2");
  cmp_ok(ts.offsets[0], "==", 5, "Offsets are sorted (first is 5)");
  cmp_ok(ts.values[0], "==", 50, "Value for offset 5 is correct");
  cmp_ok(ts.offsets[1], "==", 10, "Offsets are sorted (second is 10)");
  cmp_ok(ts.values[1], "==", 100, "Value for offset 10 is correct");

  timeseries_delete(&ts);
}

void test_timeseries_add_observation_overwrites(void) {
  diag("Testing timeseries_add_observation (overwrite)");

  struct Timeseries ts;
  timeseries_initialize(&ts);
  set_domain(&ts, 2025, 11, 1, 9, 0, 0);

  timeseries_add_observation(&ts, 5, 100);
  timeseries_add_observation(&ts, 5, 200);

  cmp_ok((int)ts.size, "==", 1, "Adding same offset twice keeps size at 1");
  cmp_ok(ts.offsets[0], "==", 5, "Offset remains 5");
  cmp_ok(ts.values[0], "==", 200, "Value is overwritten to 200");

  timeseries_delete(&ts);
}

void test_timeseries_add_observation_realloc_grows_capacity(void) {
  diag("Testing timeseries_add_observation (realloc growth)");

  struct Timeseries ts;
  timeseries_initialize(&ts);
  set_domain(&ts, 2025, 11, 1, 9, 0, 0);

  timeseries_add_observation(&ts, 0, 1);
  timeseries_add_observation(&ts, 1, 2);
  timeseries_add_observation(&ts, 2, 3);

  cmp_ok((int)ts.size, "==", 3, "Size becomes 3 after 3 insertions");
  ok(ts.capacity >= 3u, "Capacity grew to fit at least 3 elements");
  cmp_ok(ts.offsets[0], "==", 0, "Offsets[0] == 0");
  cmp_ok(ts.offsets[1], "==", 1, "Offsets[1] == 1");
  cmp_ok(ts.offsets[2], "==", 2, "Offsets[2] == 2");

  timeseries_delete(&ts);
}

void test_timeseries_min_max_amplitude_empty(void) {
  diag("Testing timeseries_min_value/max_value/amplitude (empty)");

  struct Timeseries ts;
  timeseries_initialize(&ts);
  set_domain(&ts, 2025, 11, 1, 9, 0, 0);

  cmp_ok(timeseries_min_value(&ts), "==", INT_MAX,
         "Min of empty timeseries is INT_MAX");
  cmp_ok(timeseries_max_value(&ts), "==", INT_MIN,
         "Max of empty timeseries is INT_MIN");
  cmp_ok((int)timeseries_amplitude(&ts), "==", 0,
         "Amplitude of empty timeseries is 0");

  timeseries_delete(&ts);
}

void test_timeseries_min_max_amplitude_nonempty(void) {
  diag("Testing timeseries_min_value/max_value/amplitude (non-empty)");

  struct Timeseries ts;
  timeseries_initialize(&ts);
  set_domain(&ts, 2025, 11, 1, 9, 0, 0);

  timeseries_add_observation(&ts, 0, 10);
  timeseries_add_observation(&ts, 5, -5);
  timeseries_add_observation(&ts, 2, 7);

  cmp_ok(timeseries_min_value(&ts), "==", -5, "Min value is -5");
  cmp_ok(timeseries_max_value(&ts), "==", 10, "Max value is 10");
  cmp_ok((int)timeseries_amplitude(&ts), "==", 15, "Amplitude is 15");

  timeseries_delete(&ts);
}

void test_timeseries_duration_manual_domain(void) {
  diag("Testing timeseries_duration (manual domain)");

  struct Timeseries ts;
  timeseries_initialize(&ts);

  datetime_initialize(&ts.start_datetime, 2025, 11, 1, 9, 0, 0);
  ts.last_datetime = datetime_copy(&ts.start_datetime);
  datetime_add_seconds(&ts.last_datetime, 120);

  cmp_ok((int)timeseries_duration(&ts), "==", 120, "Duration is 120 seconds");

  timeseries_delete(&ts);
}

void test_timeseries_interpolation_exact_and_between(void) {
  diag("Testing timeseries_interpolation (exact and between)");

  struct Timeseries ts;
  timeseries_initialize(&ts);

  datetime_initialize(&ts.start_datetime, 2025, 11, 1, 9, 0, 0);
  ts.last_datetime = datetime_copy(&ts.start_datetime);
  datetime_add_seconds(&ts.last_datetime, 10);

  timeseries_add_observation(&ts, 0, 0);
  timeseries_add_observation(&ts, 10, 10);

  struct Datetime t0 = datetime_copy(&ts.start_datetime);
  struct Datetime t5 = datetime_copy(&ts.start_datetime);
  struct Datetime t10 = datetime_copy(&ts.start_datetime);
  datetime_add_seconds(&t5, 5);
  datetime_add_seconds(&t10, 10);

  cmp_ok(timeseries_interpolation(&ts, &t0), "==", 0,
         "Interpolation at start is exact");
  cmp_ok(timeseries_interpolation(&ts, &t5), "==", 5,
         "Interpolation at +5 is 5");
  cmp_ok(timeseries_interpolation(&ts, &t10), "==", 10,
         "Interpolation at end is exact");

  datetime_delete(&t0);
  datetime_delete(&t5);
  datetime_delete(&t10);
  timeseries_delete(&ts);
}

void test_timeseries_interpolation_rounding(void) {
  diag("Testing timeseries_interpolation (rounding)");

  struct Timeseries ts;
  timeseries_initialize(&ts);

  datetime_initialize(&ts.start_datetime, 2025, 11, 1, 9, 0, 0);
  ts.last_datetime = datetime_copy(&ts.start_datetime);
  datetime_add_seconds(&ts.last_datetime, 10);

  timeseries_add_observation(&ts, 0, 0);
  timeseries_add_observation(&ts, 10, 9);

  struct Datetime t5 = datetime_copy(&ts.start_datetime);
  datetime_add_seconds(&t5, 5);

  // expected: (1-p)*0 + p*9 where p=0.5 => 4.5 => cast to int => 4
  cmp_ok(timeseries_interpolation(&ts, &t5), "==", 4,
         "Interpolation at +5 casts 4.5 to 4");

  datetime_delete(&t5);
  timeseries_delete(&ts);
}

int main(void) {
  test_timeseries_initialize();
  test_timeseries_add_observation_inserts_sorted();
  test_timeseries_add_observation_overwrites();
  test_timeseries_add_observation_realloc_grows_capacity();
  test_timeseries_min_max_amplitude_empty();
  test_timeseries_min_max_amplitude_nonempty();
  test_timeseries_duration_manual_domain();
  test_timeseries_interpolation_exact_and_between();
  test_timeseries_interpolation_rounding();
  done_testing();
}
