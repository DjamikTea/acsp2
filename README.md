## Окружение

Основная цель — Linux x86-64. Исходники ассемблера используют GNU assembler, синтаксис Intel.
На Linux нужны GCC, GNU Make, binutils, GDB, Python 3, Clang и Valgrind. На macOS с Rosetta
Part 2 и Lab 3 можно собрать командой make с параметром **CC='clang -arch x86_64'**.
Проверки с ASan/UBSan и Valgrind выполняются в Linux.

В Ubuntu зависимости устанавливаются так:

    apt-get update
    apt-get install -y build-essential clang gdb python3 valgrind

При наличии Docker на Mac можно открыть среду Linux x86-64 из корня проекта:

    docker run --rm -it --platform linux/amd64 -v "$PWD:/lab" -w /lab ubuntu:24.04 bash

## Part 1

    make -C part1
    make -C part1 run
    make -C part1 print
    make -C part1 test SEED=123
    make -C part1 check

Обычная сборка сравнивает две функции и сохраняет ответы в **res_base**, **res_mod** и **ok**.
Для значения 0xDEADBEEF цель **print** выводит 24. Цель **test** запускает граничные случаи
и миллион входов xorshift32. Цель **check** подставляет 69 входов через GDB в готовый бинарник
и сверяет результаты с подсчётом единиц в двоичной строке.

## Part 2

    make -C part2
    ./part2/build/rotate 3 --seed 1
    ./part2/build/rotate_shared 4 --seed 7 --impl inline
    ./part2/build/rotate 1024 --seed 7 --impl ref --quiet
    make -C part2 test
    make -C part2 CC=clang sanitize
    make -C part2 memcheck

Первый аргумент — размер стороны. **--min** и **--max** задают включительные границы типа
int32_t. **--seed** принимает uint64_t. Если зерно пропущено, программа использует время и
печатает выбранное зерно. **--impl** принимает asm (по умолчанию), inline или ref.
**--quiet** скрывает матрицы. Параметр **--cols** позволяет явно передать число столбцов.
Размер справа от **--cols** должен совпадать с первым аргументом.

Проект собирает два исполняемых файла. **rotate** использует статическую библиотеку,
**rotate_shared** — разделяемую. Подробности алгоритма, ABI и экспериментов приведены
в [отчёте](REPORT.md).

## Lab 3

    make -C lab3
    make -C lab3 run INPUT=file ARG=src/sample.txt
    make -C lab3 run INPUT=rng ARG=4 MIN=-9 MAX=9 SEED=1
    printf '2\n1 2\n3 4\n' | make -C lab3 run INPUT=console
    make -C lab3 run INPUT=file ARG=src/sample.txt OP=trace
    make -C lab3 run INPUT=file ARG=src/sample.txt LOG=1
    make -C lab3 run DEBUG=1
    make -C lab3 test
    make -C lab3 help

У файла и консольного ввода один формат. Сначала идёт размер стороны, затем элементы по
строкам, разделённые пробелами или переводами строки. Для примера 3×3 числа от 1 до 9
после поворота идут строками **7 4 1**, **8 5 2**, **9 6 3**. Также доступны
**OP=trace**, **OP=sum** и **OP=max**.

Исходники Lab 3 находятся в **lab3/src/**. GNU Make собирает объекты в **lab3/bin/** и
использует модуль поворота прямо из **part2/**. **LOG=1** включает отладочный вывод,
а **DEBUG=1** собирает с символами и запускает GDB при вызове цели **run**.

Проверка инкрементальной сборки:

    make -C lab3
    make -C lab3
    touch lab3/src/data.c
    make -C lab3

Второй вызов сохраняет объекты и исполняемый файл. После touch пересобирается data.o
и повторяется линковка. Для очистки есть цель **clean** в каждом каталоге.
