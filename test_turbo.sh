#!/bin/bash
# Test the fixed turbo engine simulator

echo "Testing Ford 2.3L EcoBoost with fixed turbo calculations..."
echo ""

# Load EcoBoost and run dyno test
cat << EOF | ./build/engine_simulator 2>&1 | grep -A 100 "DYNO RESULTS"
1
4
4
1000
7000
500
0
EOF
