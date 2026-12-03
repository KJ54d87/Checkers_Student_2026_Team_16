#include <StudentAI.h>

int main(){
    StudentAI sAI{10, 10, 2};
    MCTree tree{sAI.board, 1, 1.7};
    tree.search(1000);
}
