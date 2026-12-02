#!/usr/bin/env bash
# Test Vocal Rack met pluginval (gratis tool van Tracktion die plugins test zoals een DAW dat doet:
# laden, parameters, state opslaan/laden, verschillende samplerates en blokgroottes, enz.).
#
# Gebruik:  ./test_pluginval.sh          (test VST3 en AU)
#           ./test_pluginval.sh 10       (strengheid 1-10, standaard 5)
set -euo pipefail
cd "$(dirname "$0")"

STRICTNESS="${1:-5}"
TOOLS="build/tools"
PLUGINVAL="$TOOLS/pluginval.app/Contents/MacOS/pluginval"

VST3="$HOME/Library/Audio/Plug-Ins/VST3/Vocal Rack.vst3"
AU="$HOME/Library/Audio/Plug-Ins/Components/Vocal Rack.component"

# 1) pluginval downloaden (eenmalig)
if [ ! -x "$PLUGINVAL" ]; then
  echo "==> pluginval downloaden"
  mkdir -p "$TOOLS"
  curl -L --fail -o "$TOOLS/pluginval_macOS.zip" \
    "https://github.com/Tracktion/pluginval/releases/latest/download/pluginval_macOS.zip"
  unzip -q -o "$TOOLS/pluginval_macOS.zip" -d "$TOOLS"
  rm -f "$TOOLS/pluginval_macOS.zip"
fi

if [ ! -d "$VST3" ]; then
  echo "Plugin niet gevonden. Bouw eerst met:  ./build.sh"
  exit 1
fi

RESULT=0

echo ""
echo "==> VST3 testen (strengheid $STRICTNESS)"
if "$PLUGINVAL" --strictness-level "$STRICTNESS" --validate-in-process --validate "$VST3"; then
  echo "VST3: GESLAAGD"
else
  echo "VST3: MISLUKT (zie de meldingen hierboven)"
  RESULT=1
fi

if [ -d "$AU" ]; then
  echo ""
  echo "==> AU testen (strengheid $STRICTNESS)"
  if "$PLUGINVAL" --strictness-level "$STRICTNESS" --validate-in-process --validate "$AU"; then
    echo "AU: GESLAAGD"
  else
    echo "AU: MISLUKT (zie de meldingen hierboven)"
    RESULT=1
  fi
fi

echo ""
if [ "$RESULT" = "0" ]; then
  echo "Alles geslaagd. Klaar om te delen."
else
  echo "Er zijn fouten gevonden. Plak de meldingen in de chat, dan lossen we ze op."
fi
exit "$RESULT"
