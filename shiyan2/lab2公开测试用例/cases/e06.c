int main() {
    int i = 65;

    while (i < 675) {
        if (i % 365 == 285) {
            println_int(i);
            break;
        }
        
        if (i % 32 == 0) {
            println_int(i);
        }

        i = i + 1;
    }
    
    return 0;
}
