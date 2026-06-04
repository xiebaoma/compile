int add(int a, int b) {
    return a * 10 + b;
}
int mix(int a, int b, int c) {
    return add(a, b) + c;
}
int main() {
    println_int(add(3, 7));
    println_int(mix(1, 2, 30));
    return 0;
}
