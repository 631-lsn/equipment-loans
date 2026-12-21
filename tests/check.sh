#!/bin/sh
# Invoked from the repository root by make test.
set -eu
dir=$(mktemp -d build/check.XXXXXX)
trap 'rm -rf "$dir"' EXIT

for test in t1_equipment t3_loan_desk t4_storage; do
    (cd "$dir" && "../$test")
    echo "PASS $test"
done

mkdir "$dir/data"
desk() {
    (cd "$dir" && ../desk)
}

expect() {
    if ! grep -Fq "$2" "$dir/$1"; then
        echo "FAIL $1: expected '$2'" >&2
        cat "$dir/$1" >&2
        exit 1
    fi
}

# Add five cameras, lend two, reject a request for four, then save.
printf '1\n1\nC001\nCanon R6\n5\n4\n1\nC001\nZhang San\n2\n4\n1\nC001\nLi Si\n4\n0\n' | desk > "$dir/lend.log"
expect lend.log '借出成功：单号 1001'
expect lend.log '库存不足（可借 3'
expect data/loans.txt 'E,Camera,C001,Canon R6,5,2'
expect data/loans.txt 'L,1001,C001,Zhang San,2,1,8,-1'

# Restart, inspect the overdue report, return twice, then check stock.
printf '3\n10\n5\n10\n1001\n5\n10\n1001\n3\n10\n0\n' | desk > "$dir/return.log"
expect return.log '已载入：设备1 个，借出单 1 条'
expect return.log '滞纳金合计：40 元'
expect return.log '归还成功：单号 1001，逾期 2 天，滞纳金 40 元'
expect return.log '该单已归还'
expect return.log '总库存 5，已借出 0，可借 5'
expect return.log '滞纳金合计：0 元'
expect data/loans.txt 'L,1001,C001,Zhang San,2,1,8,10'
echo 'PASS CLI loan, restart and return'

# Load the distributed sample and exercise both search modes.
cp data/sample.txt "$dir/data/sample.txt"
printf '6\nb\ndata/sample.txt\n2\na\ncanon\n2\nb\n张三\n0\n' | desk > "$dir/sample.log"
expect sample.log '已载入：设备 3 条，借出单 2 条'
expect sample.log '总 5 / 已借 2 / 可借 3'
expect sample.log '单号 1001  C001 Canon R6'
cmp data/sample.txt "$dir/data/loans.txt"
echo 'PASS sample, search and save'
