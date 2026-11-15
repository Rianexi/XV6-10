#!/sh
export SHEBANG_MAX_DEPTH=1
echo limit 1
./d1.sh
./d5.sh
./d10.sh

export SHEBANG_MAX_DEPTH=5
echo limit 5
./d1.sh
./d5.sh
./d10.sh

export SHEBANG_MAX_DEPTH=10
echo limit 10
./d1.sh
./d5.sh
./d10.sh
