#!/bin/bash
# Compare Reliable vs Unreliable results

echo "=== UNRELIABLE MODE ==="
grep "scalar Tictoc.pc1" simulations/results/Unreliable-0.sca

echo ""
echo "=== RELIABLE MODE ==="
grep "scalar Tictoc.pc1" simulations/results/Reliable-0.sca

echo ""
echo "=== COMPARISON ==="
echo "Key Differences:"
echo "- Reliable has RETRANSMISSIONS (>0)"
echo "- Reliable eventually delivers ALL packets"
echo "- Unreliable has LOWER packet count but NO retries"
