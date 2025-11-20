#!/bin/bash
# Test all engines with new physics

echo "========================================="
echo "Testing All Engines with Updated Physics"
echo "========================================="
echo ""

# Test each engine
for preset in "1:K20A" "2:2JZ-GTE" "3:LS7" "4:EcoBoost" "5:Hellcat" "6:Coyote_NA" "7:Coyote_TT" "8:Coyote_Whipple"; do
    IFS=':' read -r num name <<< "$preset"
    echo "========== $name =========="
    cat << EOF | ./build/engine_simulator 2>&1 | grep -A 5 "Peak Power"
1
$num
4
1000
7500
500
0
EOF
    echo ""
done
