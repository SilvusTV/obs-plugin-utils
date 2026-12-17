#include "../src/separator-name.hpp"

int main()
{
    return parse_separator("----").active &&
           parse_separator("----").title.isEmpty() &&
           parse_separator("-- Audio --").title == "Audio" &&
           parse_separator("--  Caméras  --").title == "Caméras" &&
           !parse_separator("--   --").active &&
           !parse_separator("---").active &&
           !parse_separator("-- Audio").active ? 0 : 1;
}
