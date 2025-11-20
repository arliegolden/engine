#!/bin/bash
# Test the 2JZ-GTE

echo "Testing Toyota 2JZ-GTE (Supra Turbo)..."
echo ""

cat << EOF | ./build/engine_simulator 2>&1 | grep -A 25 "DYNO RESULTS"
1
2
4
1000
7000
500
0
EOF
