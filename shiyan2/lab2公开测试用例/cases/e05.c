int main() {
    int i = 0;
    while (i < 7) {
        int j = 0;
        while (j < 8) {
            println_int(i * 3 + j);
            j = j + 1;
        }
        i = i + 1;
    }
    return 0;
}
