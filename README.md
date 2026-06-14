# Zero-Assembler-Virtual-Machine-zasm-
A lightweight, custom-built Virtual Machine (VM) and Assembler written entirely in C from scratch. This project demonstrates the core concepts of computer architecture, including a Fetch-Decode-Execute cycle CPU, a state-machine-based lexical analyzer, and a multi-output CLI tool pipeline.

FeaturesCustom Virtual Machine (VM): Features a functional CPU with 4 general-purpose registers (R0-R3), an Instruction Pointer (IP), a Stack Pointer (SP), and dynamic memory allocation (256 Bytes).State Machine Lexer: A robust lexical analyzer built from scratch (without standard tokenization libraries) to parse assembly text character-by-character, handle whitespaces/comments, and detect syntax errors.Two-Pass Pipeline: Compiles human-readable .zasm assembly files into pure binary byte-code (.zx files) before execution.Syntax Highlighting Generator: A built-in -c flag that acts as a code formatter, converting .zasm files into stylized HTML pages with color-coded tokens.🛠️ The Instruction Set Architecture (ISA)The VM supports 18 custom opcodes. Each instruction is exactly 3 bytes long (Opcode, Left Operand, Right Operand).MnemonicOpcodeDescriptionADD0Adds two immediate values and stores in OUTPUTSUB1Subtracts two immediate valuesMUL2Multiplies two immediate valuesDIV3Divides two immediate values (includes division by zero protection)MOD4Calculates the modulo of two immediate valuesSTP5Halts the Virtual Machine executionLDI6Loads an immediate value into a Register (LDI Rx, IMM)ADR7Adds an immediate value to a Register's current valueSUR8Subtracts an immediate value from a Register's current valueINC9Increments a Register's value by 1DEC10Decrements a Register's value by 1JMP11Unconditional jump to a specific memory addressCMP12Compares two Registers and sets processor flags (FLAG_ZERO, etc.)JE/JZ13Jump if Equal / Jump if Zero (Conditional Jump)STI14Stores an immediate value into a specific memory addressLDM15Loads a value from a memory address into a RegisterPUSH16Pushes an immediate value onto the StackPOP17Pops the top value from the Stack into a Register💻 Installation & CompilationSince the project is written in standard C, you only need gcc (or any C compiler) to build the CLI tool.Clone the repository:Bashgit clone https://github.com/yourusername/zasm.git
cd zasm
Compile the source code:Bashgcc compiler.c -o zasm
🎮 UsageThe zasm CLI tool supports two main modes:1. Compile and Execute ModeThis command parses the assembly file, compiles it into a .zx binary executable, and immediately runs it inside the Virtual Machine.Bash./zasm filename.zasm
2. Generate HTML (Syntax Highlighting) ModeThis command parses the assembly file and generates a beautifully formatted filename.html file with syntax highlighting, without executing the code.Bash./zasm -c filename.zasm
📄 Example Program (test.zasm)Here is an example of a program written for the Zero Assembler. It demonstrates math, memory manipulation, stack usage, and conditional jumps.Plaintext; 1. Registers Loading
LDI R0, 10      ; R0 = 10
LDI R1, 5       ; R1 = 5
ADR R0, 2       ; R0 = 10 + 2 = 12

; 2. Stack Operations
PUSH 42         ; Push 42 to stack
POP R3          ; Pop from stack into R3

; 3. Compare and Jump
CMP R2, R2      ; Compare R2 with itself (sets FLAG_ZERO)
JE 33           ; Jump to instruction at address 33

STP 1           ; This will be skipped

; 4. Halt
STP 0           ; Halt machine gracefully
