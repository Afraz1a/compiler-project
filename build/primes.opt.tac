INDEX , OP , ARG1 , ARG2 , RESULT
-----------------------------------
0 , alloc , uint16 , 1 , limit
1 , alloc , uint16 , 1 , n
2 , alloc , uint16 , 1 , count
3 , alloc , uint32 , 1 , total
4 , alloc , uint16 , 1 , d
5 , alloc , int16 , 1 , prime
6 , copy , 40 , - , limit
7 , copy , 2 , - , n
8 , copy , 0 , - , count
9 , copy , 0 , - , total
10 , label , L0 , - , -
11 , lt , n , limit , t0
12 , iffalse , t0 , L1 , -
13 , copy , 2 , - , d
14 , copy , 1 , - , prime
15 , label , L2 , - , -
16 , mul , d , d , t1
17 , le , t1 , n , t2
18 , iffalse , t2 , L3 , -
19 , mod , n , d , t3
20 , eq , t3 , 0 , t4
21 , iffalse , t4 , L4 , -
22 , copy , 0 , - , prime
23 , goto , L3 , - , -
24 , label , L4 , - , -
25 , add , d , 1 , d
26 , goto , L2 , - , -
27 , label , L3 , - , -
28 , copy , 0 , - , t6
29 , eq , prime , 1 , t7
30 , iffalse , t7 , L5 , -
31 , eq , n , 1 , t9
32 , not , t9 , - , t8
33 , iffalse , t8 , L5 , -
34 , copy , 1 , - , t6
35 , label , L5 , - , -
36 , iffalse , t6 , L6 , -
37 , write , n , - , -
38 , write , " is prime" , - , -
39 , line , - , - , -
40 , add , count , 1 , count
41 , add , total , n , total
42 , label , L6 , - , -
43 , add , n , 1 , n
44 , goto , L0 , - , -
45 , label , L1 , - , -
46 , write , "primes below " , - , -
47 , write , limit , - , -
48 , write , " = " , - , -
49 , write , count , - , -
50 , line , - , - , -
51 , write , "their sum = " , - , -
52 , write , total , - , -
53 , line , - , - , -
54 , stop , - , - , -
-----------------------------------
total instructions = 55
