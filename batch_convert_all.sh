#!/bin/bash
# Comprehensive batch conversion for etc2vgm
# Converts all COP files from cop-good and cop-good/1 directories

echo "etc2vgm - Complete Batch Conversion"
echo "===================================="
echo ""

# Create output directory
mkdir -p vgm_output
mkdir -p vgm_output/collection1

# Counters
total_count=0
success_count=0
failed_count=0

# Function to convert a file
convert_file() {
    local copfile="$1"
    local outfile="$2"
    local display_name="$3"

    total_count=$((total_count + 1))
    echo -n "[$total_count] Converting $display_name..."

    if ./etc2vgm.exe "$copfile" "$outfile" 2 > /dev/null 2>&1; then
        copsize=$(stat -c%s "$copfile" 2>/dev/null || stat -f%z "$copfile")
        vgmsize=$(stat -c%s "$outfile" 2>/dev/null || stat -f%z "$outfile")

        # Format sizes in KB
        copsize_kb=$(echo "scale=1; $copsize / 1024" | bc)
        vgmsize_kb=$(echo "scale=1; $vgmsize / 1024" | bc)

        echo " OK (${copsize_kb}KB -> ${vgmsize_kb}KB)"
        success_count=$((success_count + 1))
    else
        echo " FAILED"
        failed_count=$((failed_count + 1))
    fi
}

# Convert files from cop-good root directory
echo "Converting files from ../cop-good/ (root)..."
echo ""

for copfile in ../cop-good/*.cop; do
    if [ -f "$copfile" ]; then
        filename=$(basename "$copfile" .cop)
        outfile="vgm_output/${filename}.vgm"
        convert_file "$copfile" "$outfile" "$filename"
    fi
done

echo ""

# Convert files from cop-good/1 subdirectory
echo "Converting files from ../cop-good/1/..."
echo ""

for copfile in ../cop-good/1/*.cop; do
    if [ -f "$copfile" ]; then
        filename=$(basename "$copfile" .cop)
        outfile="vgm_output/collection1/${filename}.vgm"
        convert_file "$copfile" "$outfile" "1/$filename"
    fi
done

echo ""
echo "===================================="
echo "Summary:"
echo "  Total:   $total_count files"
echo "  Success: $success_count files"
echo "  Failed:  $failed_count files"
echo ""

if [ $success_count -gt 0 ]; then
    echo "VGM files saved to:"
    echo "  - vgm_output/ (main collection)"
    echo "  - vgm_output/collection1/ (from cop-good/1/)"
    echo ""

    # Calculate statistics
    echo "Statistics:"

    total_cop_size=0
    total_vgm_size=0
    file_count=0

    # Count files from main directory
    for vgmfile in vgm_output/*.vgm; do
        if [ -f "$vgmfile" ]; then
            vgmsize=$(stat -c%s "$vgmfile" 2>/dev/null || stat -f%z "$vgmfile")
            total_vgm_size=$((total_vgm_size + vgmsize))
            file_count=$((file_count + 1))
        fi
    done

    # Count files from collection1 directory
    for vgmfile in vgm_output/collection1/*.vgm; do
        if [ -f "$vgmfile" ]; then
            vgmsize=$(stat -c%s "$vgmfile" 2>/dev/null || stat -f%z "$vgmfile")
            total_vgm_size=$((total_vgm_size + vgmsize))
            file_count=$((file_count + 1))
        fi
    done

    if [ $file_count -gt 0 ]; then
        avg_size=$((total_vgm_size / file_count / 1024))
        total_mb=$(echo "scale=2; $total_vgm_size / 1048576" | bc)
        echo "  Average VGM size: ${avg_size} KB"
        echo "  Total VGM size: ${total_mb} MB"
        echo "  Total files converted: $file_count"
    fi
fi

echo ""
echo "Conversion complete!"
