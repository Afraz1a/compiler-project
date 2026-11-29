INDEX , OP , ARG1 , ARG2 , RESULT
-----------------------------------
0 , alloc , int32 , 1 , count
1 , alloc , int16 , 10 , marks
2 , alloc , int16 , 1 , lowest
3 , alloc , int16 , 1 , highest
4 , alloc , int32 , 1 , sum
5 , alloc , int32 , 1 , passed
6 , alloc , int32 , 1 , k
7 , alloc , int32 , 1 , mean
8 , alloc , char , 1 , grade
9 , copy , 10 , - , count
10 , store , 0 , 72 , marks
11 , store , 1 , 48 , marks
12 , store , 2 , 91 , marks
13 , store , 3 , 65 , marks
14 , store , 4 , 33 , marks
15 , store , 5 , 88 , marks
16 , store , 6 , 57 , marks
17 , store , 7 , 79 , marks
18 , store , 8 , 95 , marks
19 , store , 9 , 61 , marks
20 , copy , 32767 , - , lowest
21 , neg , 32768 , - , t0
22 , copy , t0 , - , highest
23 , copy , 0 , - , sum
24 , copy , 0 , - , passed
25 , copy , 0 , - , k
26 , label , L0 , - , -
27 , lt , k , count , t1
28 , iffalse , t1 , L1 , -
29 , load , marks , k , t2
30 , lt , t2 , lowest , t3
31 , iffalse , t3 , L2 , -
32 , load , marks , k , t4
33 , copy , t4 , - , lowest
34 , label , L2 , - , -
35 , load , marks , k , t5
36 , gt , t5 , highest , t6
37 , iffalse , t6 , L3 , -
38 , load , marks , k , t7
39 , copy , t7 , - , highest
40 , label , L3 , - , -
41 , load , marks , k , t8
42 , add , sum , t8 , t9
43 , copy , t9 , - , sum
44 , load , marks , k , t10
45 , ge , t10 , 50 , t11
46 , iffalse , t11 , L4 , -
47 , add , passed , 1 , t12
48 , copy , t12 , - , passed
49 , label , L4 , - , -
50 , add , k , 1 , t13
51 , copy , t13 , - , k
52 , goto , L0 , - , -
53 , label , L1 , - , -
54 , div , sum , count , t14
55 , copy , t14 , - , mean
56 , copy , 'F' , - , grade
57 , ge , mean , 80 , t15
58 , iffalse , t15 , L5 , -
59 , copy , 'A' , - , grade
60 , goto , L6 , - , -
61 , label , L5 , - , -
62 , ge , mean , 70 , t16
63 , iffalse , t16 , L7 , -
64 , copy , 'B' , - , grade
65 , goto , L8 , - , -
66 , label , L7 , - , -
67 , copy , 1 , - , t17
68 , ge , mean , 60 , t18
69 , iftrue , t18 , L9 , -
70 , ge , mean , 55 , t19
71 , iftrue , t19 , L9 , -
72 , copy , 0 , - , t17
73 , label , L9 , - , -
74 , iffalse , t17 , L10 , -
75 , copy , 'C' , - , grade
76 , label , L10 , - , -
77 , label , L8 , - , -
78 , label , L6 , - , -
79 , write , "lowest = " , - , -
80 , write , lowest , - , -
81 , line , - , - , -
82 , write , "highest = " , - , -
83 , write , highest , - , -
84 , line , - , - , -
85 , write , "sum = " , - , -
86 , write , sum , - , -
87 , line , - , - , -
88 , write , "mean = " , - , -
89 , write , mean , - , -
90 , line , - , - , -
91 , write , "passed = " , - , -
92 , write , passed , - , -
93 , write , " of " , - , -
94 , write , count , - , -
95 , line , - , - , -
96 , write , "grade = " , - , -
97 , write , grade , - , -
98 , line , - , - , -
99 , stop , - , - , -
-----------------------------------
total instructions = 100
