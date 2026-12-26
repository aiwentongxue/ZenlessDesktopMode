#!/bin/zsh
set -eu
project="${0:A:h:h}"
output="${1:-$project/.build/tests}"
mkdir -p "$output"
xcrun --sdk macosx clang++ -std=c++20 -Wall -Wextra -Werror \
    -I "$project/Sources" "$project/Tests/DesktopPolicyTests.cpp" \
    -o "$output/DesktopPolicyTests"
"$output/DesktopPolicyTests"

xcrun clang++ -std=c++20 -Wall -Wextra -Werror -I"$project/Sources" \
    "$project/Tests/DesktopCompatibilityTests.cpp" -o "$output/DesktopCompatibilityTests"
"$output/DesktopCompatibilityTests"

xcrun clang++ -std=c++20 -Wall -Wextra -Werror -I"$project/Sources" \
    "$project/Tests/WheelInputTests.cpp" -o "$output/WheelInputTests"
"$output/WheelInputTests"

xcrun clang++ -std=c++20 -Wall -Wextra -Werror -I"$project/Sources" \
    "$project/Tests/CityListsTests.cpp" -o "$output/CityListsTests"
"$output/CityListsTests"

xcrun clang++ -std=c++20 -fobjc-arc -Wall -Wextra -Werror -I"$project/Sources" \
    -framework AppKit -framework CoreGraphics "$project/Tests/MacWheelTests.mm" -o "$output/MacWheelTests"
"$output/MacWheelTests"
