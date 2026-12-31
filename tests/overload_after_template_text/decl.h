#pragma once
class Early;
int info(const Early* p);
class Late;
int info(const Late* p);
struct Use {
	static int early() { return Meta<Early>::get(); }
	static int late() { return Meta<Late>::get(); }
};
