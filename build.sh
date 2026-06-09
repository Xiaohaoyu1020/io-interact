set -x 
g++ -I. $1 $2 libboost_fiber.a libboost_context.a -std=c++17 -g ${@:3}
set +x