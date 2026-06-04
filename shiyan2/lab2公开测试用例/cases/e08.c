int factorial(int n) {
    if (n <= 1) {
        return 1;
    } else {
        return n * factorial(n - 1);
    }
}

int main() {
    int i = 3;
    while (i <= 15) {
        if (i % 2 == 0) {
        println_int(factorial(i));
        }
        i = i + 1;
    }
    return 0;
}
