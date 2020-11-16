make clean && make
echo

./test1
xxd test1.f8 > test1.hex
echo

./test2
xxd test2.f8 > test2.hex
echo

./test3
xxd test3.f8 > test3.hex
echo

./test4
xxd test4.f8 > test4.hex
echo

./test5
xxd test5.f8 > test5.hex
echo

./test6
xxd test6.f8 > test6.hex
echo

./test7
xxd test7.f8 > test7.hex
echo

./test8
xxd test8.f8 > test8.hex
echo

./test9
xxd test9.f8 > test9.hex
echo

# https://unix.stackexchange.com/questions/230673/how-to-generate-a-random-string
# shellcheck disable=SC2002
cat /dev/urandom | tr -dc 'a-zA-Z0-9' | fold -w 5000 | head -n 1 | ./test10
xxd test10.f8 > test10.hex
echo