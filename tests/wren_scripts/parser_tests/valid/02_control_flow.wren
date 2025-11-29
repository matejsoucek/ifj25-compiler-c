import "ifj25" for Ifj
class Program {
    static main() {
        var a
        a = 10

        if (a > 5) {
            a = a - 1
        } else {
            a = a + 1
        }

        while (a > 0) {
            a = a - 1
        }

        // output should 0
        __d = Ifj.write(a)
    }
}