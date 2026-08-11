
setup() {
  load 'bats-support/load'
  load 'bats-assert/load'
  root_dir="$(cd "$( dirname "$BATS_TEST_FILENAME" )/.." >/dev/null 2>&1 && pwd)"
  PATH="$root_dir/bin:$PATH"
  examples_dir="$root_dir/examples"
  tempo="$root_dir/bin/tempo"
}

@test "tempo describe -J works" {
  json='{"origin":"2025-11-01T09:00:00","observations":[{"offset":0,"value":1},{"offset":60,"value":3},{"offset":120,"value":2}]}'
  run "$tempo" describe -J <<< "$json"
  assert_success
  assert_output --partial "Domain:"
  assert_output --partial "Size:"
}

@test "tempo show -J works" {
  json='{"origin":"2025-11-01T09:00:00","observations":[{"offset":0,"value":10},{"offset":60,"value":20}]}'
  run "$tempo" show -J <<< "$json"
  assert_success
  assert_output --partial "2025-11-01T09:00:00 10"
  assert_output --partial "2025-11-01T09:01:00 20"
}

@test "tempo interpolate -J fails on empty timeseries" {
  json='{"origin":"2025-11-01T09:00:00","observations":[]}'
  run "$tempo" interpolate -J <<< "$json"
  assert_failure
  assert_output --partial "cannot interpolate"
}


