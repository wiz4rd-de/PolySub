#!/usr/bin/env bash
# AC-U6.1: colours, font sizes and line widths stand only in the theme table (source/ui/Theme.*).
# Lists every such literal elsewhere in the interface code and fails when there is one.
# Needs GNU grep (Linux).
set -euo pipefail
cd "$(dirname "$0")/../plugins/PolySub/source"

mapfile -t files < <(find . -name '*.cpp' -o -name '*.h' | grep -v '/ui/Theme\.' | sort)
number='[0-9][0-9.]*f?'
found=0

check() { # what, pattern
    if grep -nP "$2" "${files[@]}"; then
        echo "^ $1 outside the theme table" >&2
        found=1
    fi
}

check "colour" "Colours::|\\bColour\\(\\s*[0-9]|Colour::(from|gr)|Colour\\s+\\w+\\s*[({]\\s*[0-9]|\\bColour\\s*\\{\\s*[0-9]|0x[0-9a-fA-F]{8}\\b(?!u)"
check "font size" "\\bfont\\([^()]*,\\s*$number|FontOptions|\\bFont\\b[^;]*\\(\\s*$number|setFont\\(\\s*$number|withPointHeight|[fF]ont\\w*\\.(withHeight|setHeight)\\(\\s*$number"
check "line width" "PathStrokeType\\(?\\s*(\\w+\\s*[({]\\s*)?$number|\\bdraw(Line|Rect|Ellipse|RoundedRectangle|Arrow)\\([^;]*,\\s*$number\\);|drawDashedLine\\([^;]*,\\s*$number\\);"

if [[ $found -eq 0 ]]; then
    echo "No colour, font size or line width literals in ${#files[@]} files."
fi
exit $found
