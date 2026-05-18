import os
import re

# Regex to match C/JS style comments (both block and line comments)
# It carefully avoids removing contents inside string literals
def remove_comments(text):
    pattern = r"(\".*?\"|\'.*?\')|(/\*.*?\*/|//[^\r\n]*$)"
    # First group captures string literals (we keep these)
    # Second group captures comments (we remove these)
    regex = re.compile(pattern, re.MULTILINE | re.DOTALL)
    
    def replacer(match):
        # If the 2nd group matched, it's a comment, so replace with empty string
        if match.group(2) is not None:
            return ""
        # Otherwise, it's a string literal, so keep it
        else:
            return match.group(1)
            
    return regex.sub(replacer, text)

# The personalized header to add to the top of the files
HEADER = """/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
"""

# Files to process
files_to_clean = [
    'main.c',
    'pipeline_simulator.c',
    'parser.c',
    'alu.c',
    'branch.c',
    'globals.c',
    'parser.h',
    'globals.h',
    'pipeline.h',
    'gui/app.js',
    'gui/simulator.js'
]

for file_path in files_to_clean:
    if os.path.exists(file_path):
        with open(file_path, 'r', encoding='utf-8') as f:
            content = f.read()
        
        # Remove comments
        cleaned_content = remove_comments(content)
        
        # Remove multiple consecutive blank lines that might be left over
        cleaned_content = re.sub(r'\n\s*\n', '\n\n', cleaned_content)
        
        # Ensure it doesn't already have the header
        if "Omar Abdelbaky" not in cleaned_content:
            final_content = HEADER + cleaned_content.lstrip()
        else:
            final_content = cleaned_content.lstrip()
            
        with open(file_path, 'w', encoding='utf-8') as f:
            f.write(final_content)
        
        print(f"Cleaned {file_path}")
