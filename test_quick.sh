#!/bin/bash
# Quick automated test of the engine simulator

echo "Running quick engine simulator test..."
echo ""

# Create input commands: Load preset, view specs, run dyno, exit
cat << EOF | ./build/engine_simulator
1
2
3
4
1000
7000
500
0
EOF

echo ""
echo "Test completed!"
