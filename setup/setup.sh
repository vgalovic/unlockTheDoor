#!/bin/bash

set -e

print() {
  echo -e "\033[0;32m$1\033[0m"
}

print "Updating core index..."
arduino-cli core update-index

print "Installing Arduino Uno core..."
arduino-cli core install arduino:avr

print "Installing libraries from libraries.txt..."
while IFS= read -r lib || [[ -n "$lib" ]]; do
  if [[ -n "$lib" ]]; then
    print "Installing library: $lib"
    arduino-cli lib install "$lib"
  fi
done < libraries.txt

print "Setup complete!"
