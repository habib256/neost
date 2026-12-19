/* Second fichier du banc DWARF : deux fonctions dans leur propre unité. */
int add(int a, int b)
{
    int sum = a + b;
    return sum;
}

int twice(int a)
{
    return add(a, a);
}
