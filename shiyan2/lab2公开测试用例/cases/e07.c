int main() {
    int i = 65;

    while (i < 675) {
        if (i % 23 == 0) {
            i = i + 2;
            println_int(i);
            continue;
        }

        if (i % 32 == 0) {
            println_int(i);
        }

        i = i + 1;
    }
    return 0;
}
