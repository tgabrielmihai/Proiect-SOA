#ifndef THREADS_FIXED_POINT_H
#define THREADS_FIXED_POINT_H

typedef int fp_t;
#define Q 14
#define F (1 << Q)

#define CONVERT_TO_FP(n) ((n)*(F))
#define CONVERT_TO_INT(x) ((x)/(F))
#define CONVERT_TO_INT_ROUND(x) ((x) >= 0? ((x)+(F)/2)/(F) : ((x)-(F)/2)/(F))
#define ADD_FP(x,y) ((x)+(y))
#define SUB_FP(x,y) ((x)-(y))
#define MULT_FP(x,y) (((int64_t) (x)) * (y)/(F))
#define DIV_FP(x,y) (((int64_t) (x)) * (F) /(y))

#endif
