#!/bin/bash
# Batch conversion test script for etc2vgm

echo "etc2vgm - Batch Conversion Test"
echo "================================"
echo ""

# Create output directory
mkdir -p vgm_output

# Convert all COP files
count=0
success=0
failed=0

echo "Converting files from ../cop-good..."
echo ""

for copfile in ../cop-good/*.cop; do
    if [ -f "$copfile" ]; then
        filename=$(basename "$copfile" .cop)
        outfile="vgm_output/${filename}.vgm"

        count=$((count + 1))
        echo -n "[$count] Converting $filename..."

        if ./etc2vgm.exe "$copfile" "$outfile" > /dev/null 2>&1; then
            copsize=$(stat -c%s "$copfile" 2>/dev/null || stat -f%z "$copfile")
            vgmsize=$(stat -c%s "$outfile" 2>/dev/null || stat -f%z "$outfile")
            ratio=$(echo "scale=2; $vgmsize / $copsize" | bc)

            echo " OK (${copsize}B -> ${vgmsize}B, ${ratio}x)"
            success=$((success + 1))
        else
            echo " FAILED"
            failed=$((failed + 1))
        fi
    fi
done

echo ""
echo "================================"
echo "Summary:"
echo "  Total:   $count files"
echo "  Success: $success files"
echo "  Failed:  $failed files"
echo ""

if [ $success -gt 0 ]; then
    echo "VGM files saved to: vgm_output/"
    echo ""
    echo "Average file sizes:"
    ls -lh vgm_output/*.vgm 2>/dev/null | awk '{sum+=$5; count++} END {print "  Average: " sum/count " KB per file"}'
fi
