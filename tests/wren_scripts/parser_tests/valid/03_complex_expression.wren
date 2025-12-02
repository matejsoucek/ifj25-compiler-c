import "ifj25" for Ifj
class Program {
    static main() {
        var x
        x = 0

        x = (10 + 20 * 3) / (5 - 1)

        if ((x > 10) == (x < 50)) {
            x = 1
        } else {
            x = 0
        }

        // output should be 1
        __d = Ifj.write(x)
    }
}