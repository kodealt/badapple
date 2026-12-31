#include <iostream>
#include <fstream>
#include <cstring>

using std::ifstream;
using std::cout;
using std::flush;
using std::endl;
using std::ios;

#define MAX_WIDTH 128
#define MAX_HEIGHT 64

const char ON = '#';
const char OFF = ' ';

void clearSpace() {
    for (int r = 0; r < 10; r++) {
        cout << endl;
    }
}

void emptyframe() {
    for(int r = 0; r < MAX_HEIGHT; r++) {
        for (int w = 0; w < MAX_WIDTH; w++) {
            cout << OFF;
        }
        cout << endl;
    }
}

void fullframe() {
    for(int r = 0; r < MAX_HEIGHT; r++) {
        for (int w = 0; w < MAX_WIDTH; w++) {
            cout << ON;
        }
        cout << endl;
    }
}

void* resetArr(unsigned char* row, int size) {
    unsigned char *s = row;
    while (size--) {
        *s++ = OFF;
    }

    return row;
}

void printArr(unsigned char* arr, int size) {
    cout << "printarr: " << endl;
    int w = 0;
    unsigned char *p = arr;
    while(size--) {
        cout << *p++;
    }
}

void appendFrame(unsigned char* framearr, unsigned char* rowarr, int n) {
    memcpy(framearr + n * MAX_WIDTH, rowarr, MAX_WIDTH);
}

// TODO: first make sure that the damn thing decodes
// THEN reduce memory (byte wise)
int main() {
    const int target_bytes = 500;

    unsigned char last_row[MAX_WIDTH] = {};
    unsigned char current_row[MAX_WIDTH] = {};
    
    unsigned char full_row[MAX_WIDTH] = {};
    for (int i = 0; i < MAX_WIDTH; i++) {
        full_row[i] = ON;
    }

    unsigned char last_frame[MAX_HEIGHT][MAX_WIDTH]= {};
    unsigned char current_frame[MAX_HEIGHT][MAX_WIDTH] = {};


    ifstream badApple("./holymemoryloss.bin", ios::in|ios::binary);

    unsigned char input[target_bytes];

    if (badApple.is_open()) {
        badApple.seekg(0, ios::beg);
        badApple.read(reinterpret_cast<char*>(input), sizeof(input));
    }
    int row_n = 0;

     const unsigned char EMPTYFRAME = 0xf0;
     const unsigned char FULLFRAME  = 0xf1;
     const unsigned char LASTFRAME  = 0xff;

     const unsigned char FULLROW    = 0xfa;
     const unsigned char EMPTYROW   = 0xfe;
     const unsigned char LASTROW    = 0xfb;

     input[0x22] = FULLFRAME;
     input[0x23] = 24;
     input[0x24] = 120;
     input[0x25] = 23;

    for (int i = 0x21; i < 0x26; i++) {
        int cb = input[i];
        // assumption is that if EF or FF is passed, row_n should be 0.
        if (cb == EMPTYFRAME) {
            emptyframe();
            continue;
        } else if (cb == FULLFRAME) {
            fullframe();
            continue;
        } 

        else if (cb == LASTFRAME) {
            row_n = 0;
            memcpy(current_frame, last_frame, sizeof(last_frame));
            // printframe(current_frame);
            continue;
        } 

        else if (cb == LASTROW) {
            row_n++;
            memcpy(current_row, last_row, sizeof(last_row));
            appendFrame(&current_frame[0][0], current_row, row_n);
        }

        else if (cb == FULLROW) {
            row_n++;
            memcpy(current_row, full_row, sizeof(full_row));
            appendFrame(&current_frame[0][0], current_row, row_n);
        }

        else if (cb == EMPTYROW) {
            row_n++;
            resetArr(current_row, sizeof(current_row)); 
            appendFrame(&current_frame[0][0], current_row, row_n);
        }

        if (row_n == MAX_HEIGHT) {
            appendFrame(&current_frame[0][0], current_row, row_n);
            printArr(&current_frame[0][0], sizeof(current_frame));
            row_n = 0;
        }

        if (i + 1 < sizeof(input)) {
            if (input[i + 1] < cb) {
                appendFrame(&current_frame[0][0], current_row, row_n);
                memcpy(last_row, current_row, sizeof(current_row));
                resetArr(current_row, sizeof(current_row));
                row_n = 0;
                continue;
            } 
            unsigned int a = cb;
            unsigned int b = input[i + 1];

            for (; a < b; a++) {
                cout << a << " " ;
                current_row[a] = ON;
            }
            i++;
            
        }

        

        // clearSpace();
    }

    printArr(current_row, sizeof(current_row));

    cout << endl;
}
