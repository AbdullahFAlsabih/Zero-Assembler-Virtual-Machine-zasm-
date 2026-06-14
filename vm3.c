#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef int(*opcode_function_t)(unsigned char, unsigned char);

#define OPCODE_ADD 0
#define OPCODE_SUB 1
#define OPCODE_MUL 2
#define OPCODE_DIV 3
#define OPCODE_MOD 4
#define OPCODE_STP 5
#define OPCODE_LDI 6
#define OPCODE_ADR 7
#define OPCODE_SUR 8
#define OPCODE_INC 9
#define OPCODE_DEC 10
#define OPCODE_JMP 11
#define OPCODE_CMP 12

#define OPCODE_JE  13
#define OPCODE_JZ  13

#define OPCODE_STI 14
#define OPCODE_LDM 15

#define OPCODE_PUSH 16
#define OPCODE_POP  17

#define MEMORY_SIZE 256
#define PROGRAM_CODE_SIZE     MEMORY_SIZE - CR
#define PROGEAM_DATA_SIZE     CR - DR    
#define PROGRAM_STACK_SIZE    16

#define INSTRUCTIONS_COUNT    18
#define INSTRUCTION_SIZE      3

#define LEFT_OPERAND  CR + IP + 1
#define RIGHT_OPERAND CR + IP + 2

#define RX_COUNT 4

#define RELATIVE_DATA_ADDRESS(addr)  (DR + (addr))
#define IS_VALID_DATA_ADDRESS(addr)  (RELATIVE_DATA_ADDRESS(addr) < CR)

#define STACK_TOP  SR - SP
#define LAST_STACK_ADDRESS  MEMORY_SIZE - PROGRAM_STACK_SIZE

typedef enum {   //first add till line 68
    STATE_START,
    STATE_IN_WORD,
    STATE_IN_NUMBER
} LexerState;      

typedef enum {
    TOKEN_OPCODE,
    TOKEN_REGISTER,
    TOKEN_NUMBER,
    TOKEN_COMMA,
    TOKEN_EOF,
    TOKEN_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char text[20];
    int value;
} Token;

static unsigned char program [MEMORY_SIZE] = {0};



/* Registers */
static int IP = 0;
static unsigned char IR[INSTRUCTION_SIZE] = {0, 0, 0};
static int OUTPUT = 0;

static unsigned char FLAGS = 0;

#define FLAG_POSITIVE 0
#define FLAG_ZERO     1
#define FLAG_NEGATIVE 2

/* 0000 0000 */
/* xxxx xxNZ */

static unsigned char R0 = 0;
static unsigned char R1 = 0;
static unsigned char R2 = 0;
static unsigned char R3 = 0;

static unsigned char DR = 0; /* data register  */
static unsigned char CR = 0; /* code register  */
static unsigned char SR = 0; /* stack register */
static char SP = 0; /* stack pointer  */


static opcode_function_t current_instruction = NULL;

int opcode_add(unsigned char left_operand, unsigned char right_operand){
    return left_operand + right_operand;
}

int opcode_sub(unsigned char left_operand, unsigned char right_operand){
    return left_operand - right_operand;
}

int opcode_mul(unsigned char left_operand, unsigned char right_operand){
    return left_operand * right_operand;
}

int opcode_div(unsigned char left_operand, unsigned char right_operand){
    if(right_operand == 0){
                    printf("Exception: divide by zero\n");
                    return false;
                }
    return left_operand / right_operand;
}

int opcode_mod(unsigned char left_operand, unsigned char right_operand){
    return left_operand % right_operand;
}

static unsigned char get_rx_value(unsigned char operand){
     switch(operand){
        case 0: return R0;
        case 1: return R1;
        case 2: return R2;
        case 3: return R3;
        // skip default case
    }

    return 255;
}

static void set_rx_value(unsigned char operand, unsigned char value){
     switch(operand){
        case 0: R0 = value; return;
        case 1: R1 = value; return;
        case 2: R2 = value; return;
        case 3: R3 = value; return;
        // skip default case
    }
}

int opcode_ldi(unsigned char left_operand, unsigned char right_operand){
    switch(left_operand){
        case 0: R0 = right_operand; break;
        case 1: R1 = right_operand; break;
        case 2: R2 = right_operand; break;
        case 3: R3 = right_operand; break;
        default:
            printf("Invalid register address\n");
            exit(0);
    }

    return right_operand;
}

int opcode_stp(unsigned char left_operand, unsigned char right_operand){
    OUTPUT = left_operand;
    exit(left_operand);
}

int opcode_adr(unsigned char left_operand, unsigned char right_operand){
    if(left_operand >= RX_COUNT){
        printf("Invlaid Rx register address\n");
        exit(0);
    }

    unsigned char Rx = get_rx_value(left_operand) + right_operand;
    set_rx_value(left_operand, Rx);
    return Rx;
}

int opcode_sur(unsigned char left_operand, unsigned char right_operand){
    if(left_operand >= RX_COUNT){
        printf("Invlaid Rx register address\n");
        exit(0);
    }

    unsigned char Rx = get_rx_value(left_operand) - right_operand;
    set_rx_value(left_operand, Rx);
    return Rx;
}


int opcode_inc(unsigned char left_operand, unsigned char right_operand){
    if(left_operand >= RX_COUNT){
        printf("Invlaid Rx register address\n");
        exit(0);
    }

    unsigned char Rx = get_rx_value(left_operand);
    Rx++;
    set_rx_value(left_operand, Rx);
    return Rx;
}

int opcode_dec(unsigned char left_operand, unsigned char right_operand){
    if(left_operand >= RX_COUNT){
        printf("Invlaid Rx register address\n");
        exit(0);
    }

    unsigned char Rx = get_rx_value(left_operand);
    Rx--;
    set_rx_value(left_operand, Rx);
    return Rx;
}

int opcode_jmp(unsigned char left_operand, unsigned char right_operand){
    IP = left_operand;
    return left_operand;
}

int opcode_cmp(unsigned char left_operand, unsigned char right_operand){
    unsigned char Rx = get_rx_value(left_operand);
    unsigned char Ry = get_rx_value(right_operand);

    OUTPUT = Rx - Ry;
    FLAGS = FLAG_POSITIVE;

    if(OUTPUT == 0){
        FLAGS = FLAG_ZERO;
    }else if (OUTPUT < 0){
        FLAGS = FLAG_NEGATIVE;
    }

    return FLAGS;
}

int opcode_je(unsigned char left_operand, unsigned char right_operand){

    if(FLAGS == FLAG_ZERO){
        IP = left_operand;
        return left_operand;
    }
    
    return 255;
}



int opcode_sti(unsigned char left_operand, unsigned char right_operand){
    /* STI mem, imm */

    if(IS_VALID_DATA_ADDRESS(left_operand)){
        unsigned char target_address = RELATIVE_DATA_ADDRESS(left_operand);
        program[target_address] = right_operand;
        return right_operand;
    }

    return 255;
}

int opcode_ldm(unsigned char left_operand, unsigned char right_operand){
    /* LDM reg, mem */

    if(IS_VALID_DATA_ADDRESS(right_operand)){
        unsigned char target_address = RELATIVE_DATA_ADDRESS(right_operand);
        set_rx_value(left_operand, program[target_address]);
        return get_rx_value(left_operand);
    }

    return 255;
}

int opcode_push(unsigned char left_operand, unsigned char right_operand){
    /* PUSH imm */

    if(SP >= PROGRAM_STACK_SIZE){
        /* stack overflow */
        printf("Stackoverflow!\n");
        exit(0);
        // opcode_stp(0,0);
    }

    SP++;
    program[STACK_TOP] = left_operand;

    return left_operand;
}

int opcode_pop(unsigned char left_operand, unsigned char right_operand){
    /* POP reg */

    if(SP < 0){
        /* stack underflow */
        printf("Stackunderflow!\n");
        exit(0);
        // opcode_stp(0,0);
    }

    set_rx_value(left_operand, program[STACK_TOP]);

    SP--;
    return get_rx_value(left_operand);
}

static const opcode_function_t opcode_functions[INSTRUCTIONS_COUNT] = {
        opcode_add, opcode_sub, opcode_mul,
        opcode_div, opcode_mod, opcode_stp,
        opcode_ldi, opcode_adr, opcode_sur,
        opcode_inc, opcode_dec, opcode_jmp,
        opcode_cmp, opcode_je, opcode_sti,
        opcode_ldm, opcode_push, opcode_pop
};


static bool cpu_fetch(void){
    int byte = 0;
    if(IP >= PROGRAM_CODE_SIZE){
        /* HALT */
        exit(0);
    }

    /* Fetch */
    IR[0] = program[CR + IP];
    IR[1] = program[LEFT_OPERAND];
    IR[2] = program[RIGHT_OPERAND];

    /* Move to the next insturction */
    IP += INSTRUCTION_SIZE;
    
    return true;
}

static bool cpu_decode(void){
    if(IR[0] >= INSTRUCTIONS_COUNT){
        printf("Invalid instruction\n");
        // IR[0] = 10; // rewrite
        IR[0] = IR[1] = IR[2] = 0;
        exit(0);
    }

    current_instruction = opcode_functions[IR[0]];

    return true;
}

static bool cpu_execute(void){
    OUTPUT = current_instruction(IR[1], IR[2]);
    return true;
}

int get_opcode_from_string(const char* mnemonic) {      // fuorth add till line 371
    if (strcmp(mnemonic, "ADD") == 0) return OPCODE_ADD;
    if (strcmp(mnemonic, "SUB") == 0) return OPCODE_SUB;
    if (strcmp(mnemonic, "MUL") == 0) return OPCODE_MUL;
    if (strcmp(mnemonic, "DIV") == 0) return OPCODE_DIV;
    if (strcmp(mnemonic, "MOD") == 0) return OPCODE_MOD;
    if (strcmp(mnemonic, "STP") == 0) return OPCODE_STP;
    if (strcmp(mnemonic, "LDI") == 0) return OPCODE_LDI;
    if (strcmp(mnemonic, "ADR") == 0) return OPCODE_ADR;
    if (strcmp(mnemonic, "SUR") == 0) return OPCODE_SUR;
    if (strcmp(mnemonic, "INC") == 0) return OPCODE_INC;
    if (strcmp(mnemonic, "DEC") == 0) return OPCODE_DEC;
    if (strcmp(mnemonic, "JMP") == 0) return OPCODE_JMP;
    if (strcmp(mnemonic, "CMP") == 0) return OPCODE_CMP;
    if (strcmp(mnemonic, "JE")  == 0) return OPCODE_JE;
    if (strcmp(mnemonic, "JZ")  == 0) return OPCODE_JZ;
    if (strcmp(mnemonic, "STI") == 0) return OPCODE_STI;
    if (strcmp(mnemonic, "LDM") == 0) return OPCODE_LDM;
    if (strcmp(mnemonic, "PUSH") == 0) return OPCODE_PUSH;
    if (strcmp(mnemonic, "POP") == 0) return OPCODE_POP;
    return -1;
} 

Token get_next_token(const  char **cursor) {    //second add till line 438
    Token token = {TOKEN_ERROR, "", 0};
    LexerState state = STATE_START;
    int text_index = 0;

    while (**cursor != '\0') {
        char c = **cursor;

        switch (state) {
            case STATE_START:
                if (isspace(c)) {
                    (*cursor)++;
                } 
                else if (c == ';') {
                    while (**cursor != '\n' && **cursor != '\0') (*cursor)++;
                }
                else if (isalpha(c)) {
                    state = STATE_IN_WORD;
                    token.text[text_index++] = c;
                    (*cursor)++;
                } 
                else if (isdigit(c) || c == '-') {
                    state = STATE_IN_NUMBER;
                    token.text[text_index++] = c;
                    (*cursor)++;
                } 
                else if (c == ',') {
                    token.type = TOKEN_COMMA;
                    token.text[0] = c;
                    token.text[1] = '\0';
                    (*cursor)++;
                    return token;
                } 
                else {
                    token.type = TOKEN_ERROR;
                    token.text[0] = c;
                    token.text[1] = '\0';
                    (*cursor)++;
                    return token;
                }
                break;

            case STATE_IN_WORD:
                if (isalnum(c)) {
                    token.text[text_index++] = c;
                    (*cursor)++;
                } else {
                    token.text[text_index] = '\0'; 
                    if (toupper(token.text[0]) == 'R' && isdigit(token.text[1])) {
                        token.type = TOKEN_REGISTER;
                        token.value = atoi(&token.text[1]);
                    } else {
                        token.type = TOKEN_OPCODE;
                    }
                    return token;
                }
                break;

            case STATE_IN_NUMBER:
                if (isdigit(c)) {
                    token.text[text_index++] = c;
                    (*cursor)++;
                } else {
                    token.text[text_index] = '\0';
                    token.type = TOKEN_NUMBER;
                    token.value = atoi(token.text);
                    return token;
                }
                break;
        }
    }

    if (text_index > 0) {
        token.text[text_index] = '\0';
        if (state == STATE_IN_NUMBER) {
            token.type = TOKEN_NUMBER;
            token.value = atoi(token.text);
        } else {
            if (toupper(token.text[0]) == 'R' && isdigit(token.text[1])) {
                token.type = TOKEN_REGISTER;
                token.value = atoi(&token.text[1]);
            } else {
                token.type = TOKEN_OPCODE;
            }
        }
        return token;
    }

    token.type = TOKEN_EOF;
    return token;
}

bool compile_to_binary(const char* input_filename) {   //fifth add till 517
    FILE* in_file = fopen(input_filename, "r");
    if (!in_file) {
        printf("Error: Could not open source file %s\n", input_filename);
        return false;
    }

    char out_filename[256];
    snprintf(out_filename, sizeof(out_filename), "%s.zx", input_filename);

    FILE* out_file = fopen(out_filename, "wb");
    if (!out_file) {
        printf("Error: Could not create output file\n");
        fclose(in_file);
        return false;
    }

    char line[100];
    int current_address = 4; 

    while (fgets(line, sizeof(line), in_file)) {
        const char *cursor = line;
        Token t = get_next_token(&cursor);
        
        if (t.type == TOKEN_EOF || t.type == TOKEN_ERROR) continue;

        if (t.type == TOKEN_OPCODE) {
            program[current_address++] = get_opcode_from_string(t.text);
            
            for (int i = 0; i < INSTRUCTION_SIZE - 1; i++) {
                t = get_next_token(&cursor);
                
                if (t.type == TOKEN_COMMA) {
                    t = get_next_token(&cursor);
                }

                if (t.type == TOKEN_REGISTER || t.type == TOKEN_NUMBER) {
                    program[current_address++] = t.value;
                } else {
                    program[current_address++] = 0;
                }
            }
        }
    }
    
    fwrite(program, sizeof(unsigned char), current_address, out_file);

    fclose(in_file);
    fclose(out_file);

    printf("Successfully compiled to binary: %s\n", out_filename);
    return true;
}

   bool generate_html_file(const char* input_filename) {      //sixth add till 569

    printf("DEBUG: Attempting to open %s...\n", input_filename);
    FILE* in_file = fopen(input_filename, "r");
    if (!in_file) {
        printf("Error: Could not open source file '%s' for HTML generation. Are you sure the file exists?\n", input_filename);
        return false;
    }

    char out_filename[256];
    snprintf(out_filename, sizeof(out_filename), "%s.html", input_filename);
    printf("DEBUG: Output filename will be %s...\n", out_filename);

    FILE* out_file = fopen(out_filename, "w");
    if (!out_file) { 
        printf("Error: Could not create HTML file. Check folder permissions.\n");
        fclose(in_file); 
        return false; 
    }

    fprintf(out_file, "<!DOCTYPE html><html><head><title>%s</title></head>\n", input_filename);
    fprintf(out_file, "<body style='font-family: monospace; background-color: #1e1e1e; color: #d4d4d4; padding: 20px; font-size: 18px;'>\n");
    fprintf(out_file, "<h3>Source: %s</h3>\n<div style='background-color: #252526; padding: 15px; border-radius: 5px;'>\n", input_filename);

    char line[100];
    while (fgets(line, sizeof(line), in_file)) {
        const char *cursor = line;
        fprintf(out_file, "<div>"); 

        while(1) {
            Token t = get_next_token(&cursor);
            if (t.type == TOKEN_EOF) break;
            if (t.type == TOKEN_ERROR) break;

            if (t.type == TOKEN_OPCODE) {
                fprintf(out_file, "<span style='color: #569cd6; font-weight: bold;'>%s </span>", t.text);
            } else if (t.type == TOKEN_REGISTER) {
                fprintf(out_file, "<span style='color: #9cdcfe;'>%s </span>", t.text);
            } else if (t.type == TOKEN_NUMBER) {
                fprintf(out_file, "<span style='color: #b5cea8;'>%d </span>", t.value);
            } else if (t.type == TOKEN_COMMA) {
                fprintf(out_file, "<span style='color: #cccccc;'>%s </span>", t.text);
            }
        }
        fprintf(out_file, "</div>\n");
    }

    fprintf(out_file, "</div></body></html>\n");
    
    fclose(in_file);
    fclose(out_file);
    printf("SUCCESS! The file %s has been generated.\n", out_filename);
    return true;
}

void vm_init(void){
    // reset
    IR[0] = IR[1] = IR[2] = 0;

    DR = 0;

    CR = 4;
    IP = 0;

    SR = sizeof(program) - 1;
    SP = -1;
}
void run_virtual_machine(const char* binary_filename) { //seventh add till 606
    // 1. فتح الملف التنفيذي (.zx) للقراءة
    FILE* bin_file = fopen(binary_filename, "rb");
    if (!bin_file) {
        printf("Error: Could not open binary file %s for execution.\n", binary_filename);
        return;
    }

    memset(program, 0, MEMORY_SIZE);
    fread(program, sizeof(unsigned char), MEMORY_SIZE, bin_file);
    fclose(bin_file);

    printf("\n--- Starting VM Execution ---\n");
    
    vm_init();
    while(true){
        cpu_fetch();
        cpu_decode();
        cpu_execute();
        printf("Executed Opcode: %d | Output -> %d\n", IR[0], OUTPUT);
    }
}

  int main(int argc, char **argv){       //last add same line   was 3rd
   if (argc < 2) {
        printf("Usage: zasm [-c] <filename.zasm>\n");
        return 1; 
    }

    bool generate_html = false;
    char *filename = NULL;

    if (argc >= 3 && strcmp(argv[1], "-c") == 0) {
        generate_html = true;
        filename = argv[2]; 
    } else {
        filename = argv[1]; 
    }

    printf("Target file: %s\n", filename);

    if (generate_html) {
        printf("Mode: Generate HTML Code (-c)\n");
        generate_html_file(filename);
    }
    else{
        printf("Mode: Compile and Run (.zx)\n");
        
        if (!compile_to_binary(filename)) {
            return 1;
        }

        char bin_filename[256];
        snprintf(bin_filename, sizeof(bin_filename), "%s.zx", filename);

        run_virtual_machine(bin_filename);
    }

    return 0;
} 
