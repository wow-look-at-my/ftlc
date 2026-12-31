// Only this unit has a namespace with the name of its parent.
namespace Game::Detail::Detail {
int load(char) { return 1; }
int other = 2;
}
int nested() { return Game::Detail::Detail::load('a') + Game::Detail::Detail::other; }
