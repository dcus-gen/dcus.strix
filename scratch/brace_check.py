
import sys

def count_braces(filename):
    with open(filename, 'r', encoding='utf-8', errors='ignore') as f:
        content = f.read()
        
    stack = []
    lines = content.split('\n')
    for i, line in enumerate(lines):
        for char in line:
            if char == '{':
                stack.append(i + 1)
            elif char == '}':
                if stack:
                    stack.pop()
                else:
                    print(f"Extra closing brace at line {i + 1}")
    
    if stack:
        for line_num in stack:
            print(f"Unclosed brace starting at line {line_num}")
    else:
        print("Braces are balanced!")

if __name__ == "__main__":
    count_braces(sys.argv[1])
