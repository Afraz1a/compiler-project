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
21 , copy , -32768 , - , highest
22 , copy , 0 , - , sum
23 , copy , 0 , - , passed
24 , copy , 0 , - , k
25 , label , L0 , - , -
26 , lt , k , count , t1
27 , iffalse , t1 , L1 , -
28 , load , marks , k , t2
29 , lt , t2 , lowest , t3
30 , iffalse , t3 , L2 , -
31 , load , marks , k , lowest
32 , label , L2 , - , -
33 , load , marks , k , t5
34 , gt , t5 , highest , t6
35 , iffalse , t6 , L3 , -
36 , load , marks , k , highest
37 , label , L3 , - , -
38 , load , marks , k , t8
39 , add , sum , t8 , sum
40 , load , marks , k , t10
41 , ge , t10 , 50 , t11
42 , iffalse , t11 , L4 , -
43 , add , passed , 1 , passed
44 , label , L4 , - , -
45 , add , k , 1 , k
46 , goto , L0 , - , -
47 , label , L1 , - , -
48 , div , sum , count , t14
49 , copy , t14 , - , mean
50 , copy , 'F' , - , grade
51 , ge , t14 , 80 , t15
52 , iffalse , t15 , L5 , -
53 , copy , 'A' , - , grade
54 , goto , L6 , - , -
55 , label , L5 , - , -
56 , ge , mean , 70 , t16
57 , iffalse , t16 , L7 , -
58 , copy , 'B' , - , grade
59 , goto , L8 , - , -
60 , label , L7 , - , -
61 , copy , 1 , - , t17
62 , ge , mean , 60 , t18
63 , iftrue , t18 , L9 , -
64 , ge , mean , 55 , t19
65 , iftrue , t19 , L9 , -
66 , copy , 0 , - , t17
67 , label , L9 , - , -
68 , iffalse , t17 , L10 , -
69 , copy , 'C' , - , grade
70 , label , L10 , - , -
71 , label , L8 , - , -
72 , label , L6 , - , -
73 , write , "lowest = " , - , -
74 , write , lowest , - , -
75 , line , - , - , -
76 , write , "highest = " , - , -
77 , write , highest , - , -
78 , line , - , - , -
79 , write , "sum = " , - , -
80 , write , sum , - , -
81 , line , - , - , -
82 , write , "mean = " , - , -
83 , write , mean , - , -
84 , line , - , - , -
85 , write , "passed = " , - , -
86 , write , passed , - , -
87 , write , " of " , - , -
88 , write , count , - , -
89 , line , - , - , -
90 , write , "grade = " , - , -
91 , write , grade , - , -
92 , line , - , - , -
93 , stop , - , - , -
-----------------------------------
total instructions = 94
