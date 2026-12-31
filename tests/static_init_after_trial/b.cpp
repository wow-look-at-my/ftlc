#include "h.h"
template <class T> void Spin<T>::attr(int &k) { k += int(sizeof(T)); }
template class Spin<double>;
template class Spin<float>;
