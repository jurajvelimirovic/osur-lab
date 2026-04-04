#include <api/stdio.h>

unsigned char p1[P1SIZE] __attribute__((section(".p1")));
unsigned char p2[P2SIZE] __attribute__((section(".p2")));

void lab2setup() {
    for (int i = 0; i < P1SIZE; i++) p1[i] = 0xab;
    for (int i = 0; i < P2SIZE; i++) p2[i] = 0xab;

    // Isprintaj neke lokacije kao dokaz
    printf("p1: %d\n", p1);
    printf("p2: %d\n", p2);

    int someStackVariable = 23;
    printf("Varijabla na stogu: %d\n", &someStackVariable);

    printf("Lokacija ove funkcije: %d\n\n", &lab2setup);
}