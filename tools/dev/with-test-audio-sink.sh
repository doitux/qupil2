#!/bin/bash
# SPDX-FileCopyrightText: 2006-2026 Felix Hammer
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#
# Run a command with its audio on an isolated PulseAudio/PipeWire null sink:
# the metronome and UI tests stay silent on the real speakers. The null sink is
# removed again when the command ends and the normal output is restored.
#
#   tools/dev/with-test-audio-sink.sh ./qupil --ui-test ... --ui-test-phase only:metronome
#   tools/dev/with-test-audio-sink.sh tst_metronome
#
# Linux with pactl (PulseAudio or PipeWire's Pulse compatibility). Qt takes the
# default device explicitly, so the null sink is made the server default while the
# wrapped command runs; existing streams are moved back to their sinks immediately
# and the normal default is restored and the null sink removed afterwards. New
# streams started during the test also go to the null sink. Fails closed: without
# a null sink the command is not started.
set -u

if ! command -v pactl >/dev/null 2>&1; then
    echo "with-test-audio-sink: pactl not found; refusing to play test audio on the real output." >&2
    exit 2
fi

sink="qupil-test-$$"
module=$(pactl load-module module-null-sink sink_name="$sink" \
    sink_properties=device.description=Qupil-Test 2>/dev/null) || {
    echo "with-test-audio-sink: could not create the null sink." >&2
    exit 2
}
null_index=$(LC_ALL=C pactl list short sinks 2>/dev/null | awk -v sink="$sink" '$2 == sink { print $1; exit }')
if [ -z "$null_index" ]; then
    pactl unload-module "$module" >/dev/null 2>&1 || true
    echo "with-test-audio-sink: the null sink did not appear; not starting the command." >&2
    exit 2
fi

original_default=$(pactl get-default-sink 2>/dev/null || true)
if [ -z "$original_default" ]; then
    pactl unload-module "$module" >/dev/null 2>&1 || true
    echo "with-test-audio-sink: no default output; not starting the command." >&2
    exit 2
fi

# Remember where existing application streams play, then make the test sink the
# default and put those existing streams back. Only the wrapped command starts
# its audio afterwards.
before=$(mktemp "${TMPDIR:-/tmp}/qupil-test-audio.XXXXXX") || {
    pactl unload-module "$module" >/dev/null 2>&1 || true
    exit 2
}
LC_ALL=C pactl list short sink-inputs 2>/dev/null | awk '{ print $1, $2 }' > "$before"
pactl set-default-sink "$sink" >/dev/null 2>&1 || {
    rm -f "$before"
    pactl unload-module "$module" >/dev/null 2>&1 || true
    echo "with-test-audio-sink: could not select the null sink." >&2
    exit 2
}
while read -r input input_sink; do
    [ -n "${input:-}" ] || continue
    [ "$input_sink" = "$null_index" ] && continue
    pactl move-sink-input "$input" "$input_sink" >/dev/null 2>&1 || true
done < "$before"

cleanup() {
    pactl set-default-sink "$original_default" >/dev/null 2>&1 || true
    # Test streams and streams of other applications that started meanwhile:
    # move them back to the normal output before the null sink disappears.
    LC_ALL=C pactl list short sink-inputs 2>/dev/null |
        awk -v null="$null_index" '$2 == null { print $1 }' |
        while read -r input; do
            [ -n "${input:-}" ] || continue
            pactl move-sink-input "$input" "$original_default" >/dev/null 2>&1 || true
        done
    pactl unload-module "$module" >/dev/null 2>&1 || true
    rm -f "$before"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM HUP

PULSE_SINK="$sink" "$@"
