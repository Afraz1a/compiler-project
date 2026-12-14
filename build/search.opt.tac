INDEX , OP , ARG1 , ARG2 , RESULT
-----------------------------------
0 , alloc , int32 , 1 , size
1 , alloc , int32 , 8 , a
2 , alloc , int32 , 1 , i
3 , alloc , int32 , 1 , found
4 , copy , 8 , - , size
5 , store , 0 , 14 , a
6 , store , 1 , 7 , a
7 , store , 2 , 23 , a
8 , store , 3 , 0 , a
9 , store , 4 , 9 , a
10 , store , 5 , 0 , a
11 , store , 6 , 31 , a
12 , store , 7 , 5 , a
13 , copy , 0 , - , i
14 , copy , -1 , - , found
15 , label , L0 , - , -
16 , lt , i , size , t1
17 , iffalse , t1 , L1 , -
18 , load , a , i , t2
19 , eq , t2 , 0 , t3
20 , iffalse , t3 , L2 , -
21 , copy , i , - , found
22 , goto , L1 , - , -
23 , label , L2 , - , -
24 , add , i , 1 , i
25 , goto , L0 , - , -
26 , label , L1 , - , -
27 , lt , found , 0 , t5
28 , iffalse , t5 , L3 , -
29 , write , "no zero in the array" , - , -
30 , line , - , - , -
31 , goto , L4 , - , -
32 , label , L3 , - , -
33 , write , "first zero at index " , - , -
34 , write , found , - , -
35 , line , - , - , -
36 , label , L4 , - , -
37 , stop , - , - , -
-----------------------------------
total instructions = 38
