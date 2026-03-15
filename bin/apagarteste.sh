#!/bin/bash
# Script to add document metadata from the Gcatalog file using dclient.
# Usage: ./addGdatasetMetadata.sh <Gcatalog_file>

# Check if exactly one argument (the input file) is provided
if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <Gcatalog_file>"
    exit 1
fi

INPUT_FILE="$1"

# Check if input file exists before proceeding
if [ ! -f "$INPUT_FILE" ]; then
    echo "Error: File '$INPUT_FILE' not found."
    exit 1
fi

# Initialize a counter for processing documents
COUNT=0
COUNT2=0 




# Read the input file line by line, using tab ('\t') as a delimiter
# The first line (header) is skipped
while IFS=$'\t' read -r filename title year authors; do
    COUNT=$((COUNT + 1))

    # Print document metadata being processed
    echo "------------------------"
    echo "Filename: $filename"
    echo "Title: $title"
    echo "Year: $year"
    echo "Authors: $authors"

    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -a "$title" "$authors" $year "$filename"
    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -c $COUNT
    # /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -d $COUNT

done < <(tail -n +2 "$INPUT_FILE")


while [ $COUNT2 -lt 1645 ]; do
    COUNT2=$((COUNT2 + 1))  

    echo $COUNT2
    #sleep 0.0001
    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -d $COUNT2 

done
echo -e "\nAdded metadata for $COUNT files."