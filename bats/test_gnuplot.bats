setup() {
  load 'bats-support/load'
  load 'bats-assert/load'
  root_dir="$(cd "$( dirname "$BATS_TEST_FILENAME" )/.." >/dev/null 2>&1 && pwd)"
  PATH="$root_dir/bin:$PATH"
  examples_dir="$root_dir/examples"
  tempo="$root_dir/bin/tempo"
}

@test "tempo gnuplot génère un script gnuplot valide (ts)" {
  run bash -c "$tempo gnuplot < \"$examples_dir/6.ts\""
  assert_success

  assert_output --partial "set terminal png"
  assert_output --partial "set xdata time"
  assert_output --partial "set timefmt"
  assert_output --partial "set output"
  assert_output --partial "plot"
}

@test "tempo gnuplot -J génère un script gnuplot valide (json)" {
  run bash -c "$tempo gnuplot -J < \"$examples_dir/6.json\""
  assert_success

  assert_output --partial "set terminal png"
  assert_output --partial "set xdata time"
  assert_output --partial "set timefmt"
  assert_output --partial "set output"
  assert_output --partial "plot"
}
