#pragma once
static inline int portrait_index(int x,int y) { return x*800 + 799-y; }
static inline int portrait_x(int y) { return y<480 ? y : 479; }
static inline int portrait_y(int x) { return x<800 ? 799-x : 0; }
