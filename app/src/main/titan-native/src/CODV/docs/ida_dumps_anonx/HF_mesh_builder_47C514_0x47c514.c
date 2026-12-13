// HF_mesh_builder_47C514 @ 0x47c514 size=21856
__int64 __fastcall sub_47C514(__int64 v1061_1, __int64 *a2, __int128 *a3)
{
  __int64 v6; // x8
  __int64 v7; // x9
  __int64 n20000; // x1
  __int64 v9; // x1
  __int64 v1142_1; // x0
  __int128 v11; // q1
  long double v1096_1; // q2
  unsigned __int64 v1097_1; // d4
  unsigned __int64 v14; // d5
  unsigned __int64 v15; // d6
  unsigned __int64 v16; // d17
  __int64 v17; // x8
  __int64 v18; // x9
  __int64 v19; // x22
  __int64 v20; // x23
  unsigned __int64 v21; // x24
  __int64 *v22; // x8
  __int64 v23; // x10
  __int64 v24; // x27
  unsigned int *v25; // x8
  unsigned int *v1147_1; // x20
  unsigned int *v1148_1; // x22
  unsigned __int64 n0x3DF; // x9
  unsigned int *v1147_2; // x8
  unsigned int *v1147_3; // x11
  unsigned __int64 v31; // x9
  __int64 v32; // x12
  char v33; // w14
  unsigned int v34; // w15
  unsigned int v35; // w13
  unsigned int v36; // w10
  __int64 v1129_2; // x8
  __int64 v1129_1; // x8
  unsigned int *i; // x21
  unsigned int *v1148_2; // x21
  unsigned int *v1147_4; // x23
  unsigned int *v42; // x21
  __int64 v43; // d1
  unsigned int v44; // s0
  __int64 v45; // x9
  unsigned int *v1147_5; // x8
  int n6; // w8
  __int64 v48; // x8
  __int16 v49; // w10
  int v50; // w11
  __int64 v51; // x10
  __int64 v52; // x8
  __int64 v53; // x10
  unsigned int n5; // w8
  __int64 v55; // x14
  __int64 v56; // x8
  unsigned __int64 n0x14; // x9
  unsigned int v58; // w10
  __int64 v59; // x9
  __int64 v60; // d1
  char *v1171_2; // x8
  unsigned int v62; // s0
  __int64 v63; // x1
  __int128 v1151_1; // q0
  __int64 v65; // x8
  __int64 v66; // x9
  __int64 v67; // x8
  int v68; // w10
  int v69; // w11
  unsigned __int64 v70; // x12
  unsigned __int8 *v71; // x14
  __int64 v72; // x15
  int v73; // w16
  int v74; // t1
  int v75; // w11
  __int64 v76; // x22
  __int64 v77; // x21
  unsigned __int64 v78; // x24
  __int64 v79; // x28
  __int64 v80; // x0
  unsigned __int64 n8; // x10
  __int64 v82; // x8
  __int64 v83; // x9
  __int64 v84; // x12
  unsigned __int64 n8_1; // x11
  __int128 *v86; // x13
  _OWORD *v87; // x12
  unsigned __int64 v88; // x14
  __int128 v89; // q0
  __int128 v90; // q1
  __int64 v91; // x15
  __int64 v92; // x14
  unsigned __int64 v93; // x11
  __int64 *v94; // x15
  _QWORD *v95; // x14
  __int64 v96; // t1
  _BYTE *v97; // x10
  char v98; // t1
  __int64 v99; // x8
  unsigned __int64 v100; // x27
  char *v1171_1; // x26
  unsigned __int64 v102; // x9
  __int64 v103; // x28
  __int64 v104; // x27
  __int64 v105; // x8
  unsigned int *v106; // x19
  unsigned int *v1147_6; // x8
  int v108; // w8
  char v109; // w22
  __int64 v110; // x0
  __int64 v111; // x1
  __int64 v112; // x19
  unsigned int *v113; // x22
  uint16x8_t *v114; // x8
  unsigned __int16 *v115; // x9
  uint32x4_t *v116; // x12
  unsigned __int64 v117; // x10
  unsigned __int64 v118; // x11
  unsigned __int64 n0x1E; // x10
  uint32x4_t *v120; // x10
  unsigned __int16 *v121; // x11
  uint16x8_t *v122; // x15
  __int64 v123; // x13
  uint32x4_t *v124; // x12
  unsigned __int64 v125; // x16
  uint16x8_t v126; // q0
  uint16x8_t v127; // q1
  unsigned __int32 v128; // t1
  __int64 v1072_1; // x8
  unsigned int *v1102_1; // x9
  float v131; // s19
  float v132; // s5
  float v133; // s3
  float v134; // s0
  float v135; // s20
  float v136; // s23
  float v137; // s24
  float v138; // s25
  float v139; // s21
  float v140; // s6
  float v141; // s16
  float v142; // s18
  float v143; // s3
  float v144; // s6
  float v145; // s5
  float v146; // s16
  float v147; // s19
  float v148; // s20
  float v149; // s7
  float v150; // s21
  float v151; // s3
  float v152; // s22
  float v153; // s16
  float v154; // s7
  int n3; // w8
  float v1190_1; // s13
  float v1183_1; // s18
  float v1182_1; // s14
  float v159; // s3
  float v160; // s20
  float v161; // s26
  float v162; // s28
  float v163; // s8
  float v164; // s23
  float v165; // s20
  float v166; // s24
  float v167; // s21
  float v168; // s26
  float v169; // s29
  float v170; // s28
  float v171; // s8
  float v172; // s23
  float v173; // s19
  float v174; // s10
  float v175; // s27
  float v176; // s9
  float v177; // s29
  float v178; // s6
  float v179; // s30
  float v180; // s24
  float v181; // s5
  float v182; // s7
  float v183; // s23
  float v184; // s16
  float v1085_1; // s5
  float v186; // s6
  float v187; // s20
  float v188; // s12
  float v189; // s21
  float v190; // s25
  float v191; // s18
  float v192; // s26
  float v193; // s19
  float v194; // s13
  float v1074_1; // s5
  float v196; // s29
  float v197; // s30
  float v198; // s27
  float v199; // s23
  float v200; // s18
  float v201; // s17
  float v202; // s21
  float v1180_1; // s29
  float v204; // s26
  float v205; // s5
  float v206; // s6
  float v207; // s20
  float v208; // s25
  float v209; // s7
  __int128 v210; // q0
  __int64 v1161_1; // x0
  __int64 v212; // x21
  unsigned int v1075_1; // w9
  float v214; // s6
  float *v1142_2; // x22
  __int64 v216; // x9
  float v217; // s13
  __int64 v218; // x28
  __int64 v1104_1; // x19
  __int64 v220; // x20
  float v221; // s14
  float v222; // s0
  float v223; // s0
  float v224; // s1
  float v225; // s3
  float v226; // s2
  float v227; // s4
  float v228; // s1
  float v229; // s10
  float v230; // s15
  long double v1096_2; // q0
  float v232; // s8
  __int64 v1162_1; // x21
  char *v234; // x24
  unsigned __int64 v235; // x25
  unsigned __int64 v236; // x9
  __int64 v237; // x23
  unsigned __int64 v238; // x26
  char *v239; // x9
  float *v240; // x8
  unsigned __int64 n0x264_3; // x9
  float *v1142_4; // x9
  float *v243; // x10
  __int64 v244; // t1
  float *v245; // x10
  char *v246; // x15
  unsigned __int64 v247; // x11
  __int64 v248; // x14
  bool v249; // w13
  unsigned __int64 v250; // x12
  unsigned __int64 v251; // x15
  __int64 v252; // x13
  char *v253; // x11
  unsigned __int64 v1142_3; // x17
  char *v255; // x16
  unsigned __int64 v256; // x15
  bool v257; // cf
  unsigned __int64 v258; // x13
  bool v259; // w11
  bool v260; // cf
  bool v261; // w10
  bool v262; // cf
  long double *v263; // x13
  float *v264; // x14
  unsigned __int64 v265; // x11
  __int64 v266; // x15
  long double v267; // q1
  __int128 v268; // q5
  float *v1163_8; // x26
  unsigned int v1105_1; // w9
  float v271; // s8
  float v272; // s0
  unsigned int n17; // w20
  float v274; // s9
  float v275; // s11
  float v276; // s0
  long double v277; // q0
  float v278; // s10
  float v279; // s12
  char *v280; // x24
  unsigned __int64 v281; // x25
  unsigned __int64 v282; // x9
  __int64 v283; // x22
  unsigned __int64 v284; // x23
  char *v285; // x9
  float *v286; // x8
  unsigned __int64 n0x264_2; // x9
  float *v1163_10; // x9
  float *v289; // x10
  __int64 v290; // t1
  float *v291; // x10
  char *v292; // x15
  unsigned __int64 v293; // x11
  __int64 v294; // x14
  bool v295; // w13
  unsigned __int64 v296; // x12
  unsigned __int64 v297; // x15
  __int64 v298; // x13
  char *v299; // x11
  unsigned __int64 v1163_9; // x17
  char *v301; // x16
  unsigned __int64 v302; // x15
  bool v303; // cf
  unsigned __int64 v304; // x13
  bool v305; // w11
  bool v306; // cf
  bool v307; // w10
  bool v308; // cf
  long double *v309; // x13
  float *v310; // x14
  unsigned __int64 v311; // x11
  __int64 v312; // x15
  long double v313; // q1
  __int128 v314; // q5
  long double v315; // q0
  float v1070_1; // s1
  float v1106_1; // s2
  float v1087_1; // s3
  float v1065_1; // s7
  __int64 v320; // x8
  int32x2_t v321; // d4
  float v1106_2; // s28
  float v323; // s8
  float v1087_2; // s29
  float v325; // s30
  __int64 v326; // x9
  float v327; // s1
  float v328; // s2
  float v329; // s3
  float v330; // s5
  unsigned __int64 n3_3; // x10
  float v332; // s6
  float v333; // s7
  unsigned __int64 v334; // x9
  unsigned __int64 n3_4; // x11
  float v336; // s24
  float v337; // s26
  float v338; // s11
  float v339; // s10
  float v340; // s25
  float v341; // s23
  float v342; // s27
  __int64 v343; // x10
  unsigned __int64 v344; // x8
  float *v345; // x9
  float v346; // s16
  float v347; // s17
  float v348; // s18
  float v349; // s20
  float v350; // s21
  float v351; // s22
  float v352; // s18
  float v353; // s16
  float v354; // s17
  float v355; // s18
  float v356; // s16
  float v357; // s17
  float v358; // s20
  float v359; // s21
  float v360; // s22
  float v361; // s17
  float v362; // s17
  float v363; // s18
  float v364; // s16
  float v365; // s19
  __int64 v1088_2; // x15
  __int64 v1088_1; // x8
  unsigned __int64 n3_5; // x8
  unsigned __int64 v369; // x9
  unsigned __int64 v370; // x10
  int v371; // w11
  int v372; // w23
  _DWORD *v373; // x25
  __int64 v374; // x10
  __int64 v375; // x12
  unsigned __int64 v376; // x28
  unsigned __int64 v377; // x20
  unsigned __int64 v378; // x24
  unsigned __int64 v379; // x13
  unsigned __int64 v1162_27; // x8
  __int64 v1151_4; // x27
  _DWORD *v1162_25; // x25
  __int64 v385; // x22
  __int64 v386; // x25
  unsigned __int64 v387; // x19
  unsigned __int64 v388; // x8
  unsigned __int64 v389; // x26
  _DWORD *v390; // x8
  __int64 v391; // x9
  unsigned __int64 n0x1C; // x9
  long double *v393; // x13
  __int64 v394; // x10
  __int64 v395; // x9
  __int64 v396; // x14
  __int64 v1151_5; // x12
  _DWORD *v398; // x9
  long double *v399; // x8
  __int128 v400; // q1
  int v401; // t1
  _DWORD *v1162_24; // x26
  char *v403; // x28
  __int64 v404; // x26
  unsigned __int64 v405; // x22
  unsigned __int64 v406; // x8
  unsigned __int64 v407; // x27
  _DWORD *v408; // x12
  char *v409; // x8
  unsigned __int64 n0x1C_1; // x8
  _DWORD *v1162_22; // x8
  _DWORD *v412; // x9
  int v413; // t1
  char *v414; // x27
  __int64 v415; // x25
  unsigned __int64 v416; // x22
  unsigned __int64 v417; // x8
  unsigned __int64 v418; // x24
  _DWORD *v419; // x12
  char *v420; // x8
  unsigned __int64 n0x1C_2; // x8
  _DWORD *v1162_23; // x9
  _DWORD *v423; // x8
  int v424; // t1
  _DWORD *v425; // x25
  _DWORD *v426; // x9
  _DWORD *v427; // x26
  _DWORD *v428; // x25
  long double *v429; // x13
  __int64 v430; // x10
  __int64 v431; // x9
  __int64 v432; // x14
  long double *v433; // x12
  __int128 v434; // q1
  long double *v435; // x13
  __int64 v436; // x10
  __int64 v437; // x8
  __int64 v438; // x14
  long double *v439; // x12
  __int128 v440; // q1
  double v441; // d14
  float *v1163_1; // x23
  float v1108_1; // s1
  float v444; // s15
  unsigned int v1089_1; // w9
  float v446; // s9
  float v447; // s0
  unsigned int n13; // w20
  float v449; // s12
  float v450; // s13
  float v451; // s0
  long double v452; // q0
  float v453; // s10
  float v454; // s14
  char *v455; // x24
  unsigned __int64 v456; // x25
  unsigned __int64 v457; // x9
  __int64 v458; // x22
  unsigned __int64 v459; // x26
  __int64 v460; // x0
  char *v461; // x9
  float *v462; // x8
  unsigned __int64 n0x264; // x9
  float *v1163_3; // x9
  float *v465; // x10
  __int64 v466; // t1
  float *v467; // x10
  char *v468; // x15
  unsigned __int64 v469; // x11
  __int64 v470; // x14
  bool v471; // w13
  unsigned __int64 v472; // x12
  unsigned __int64 v473; // x15
  __int64 v474; // x13
  char *v475; // x11
  unsigned __int64 v1163_2; // x17
  char *v477; // x16
  unsigned __int64 v478; // x15
  bool v479; // cf
  unsigned __int64 v480; // x13
  bool v481; // w11
  bool v482; // cf
  bool v483; // w10
  bool v484; // cf
  int32x4_t *v485; // x13
  float *v486; // x14
  unsigned __int64 v487; // x11
  __int64 v488; // x15
  int32x4_t v489; // q0
  int32x4_t v490; // q1
  int32x4_t v491; // q5
  unsigned __int64 v1068_1; // d0
  __int64 v493; // x19
  __int64 v494; // x20
  __int64 v495; // x8
  unsigned __int64 n3_1; // x21
  int32x2_t v497; // d4
  int32x2_t v498; // d0
  float v499; // s1
  float v500; // s2
  float v501; // s3
  __int64 v502; // x8
  float v503; // s30
  float v504; // s31
  float v505; // s7
  unsigned __int64 v506; // x10
  __int64 n3_6; // x9
  unsigned __int64 n3_2; // x11
  float v509; // s24
  float v510; // s26
  float v511; // s11
  float v512; // s10
  float v513; // s25
  float v1063_1; // s14
  float v515; // s23
  float v516; // s27
  float v1066_1; // s12
  float v1064_1; // s15
  float v519; // s28
  float v520; // s29
  float v521; // s5
  float v522; // s6
  __int64 v523; // x12
  unsigned __int64 v524; // x8
  float *v525; // x9
  float *v526; // x10
  float v527; // s16
  float v528; // s17
  float v529; // t1
  float v530; // s16
  float v531; // s17
  float v532; // s21
  float v533; // s22
  float v534; // s18
  float v535; // s16
  float v536; // s17
  float v537; // s18
  float v538; // s16
  float v539; // s17
  float v540; // s20
  float v541; // s21
  float v542; // s22
  float v543; // s17
  float v544; // s17
  float v545; // s18
  float v546; // s16
  float v547; // s19
  __int128 v548; // q0
  __int64 v1161_3; // x8
  unsigned __int64 n482; // x9
  __int64 v551; // x8
  __int128 v552; // q0
  __int64 v1161_4; // x0
  int v1090_1; // w8
  int v555; // w26
  char *v1172_7; // x28
  int v557; // w27
  int v558; // w24
  int v559; // w25
  char *v1171_13; // x22
  char *v561; // x20
  unsigned __int64 v562; // x23
  unsigned __int64 v563; // x8
  unsigned __int64 v564; // x19
  int *v1162_8; // x8
  int *v1172_8; // x28
  unsigned __int64 v567; // x9
  __int64 v568; // x11
  __int64 v569; // x13
  long double *v570; // x11
  int *v571; // x12
  __int128 v572; // q1
  int v573; // t1
  int v574; // w23
  char *v575; // x20
  __int64 v576; // x27
  unsigned __int64 v577; // x22
  unsigned __int64 v578; // x8
  unsigned __int64 v579; // x19
  int *v1171_15; // x8
  int *v1171_14; // x9
  int *v582; // x13
  long double *v583; // x12
  unsigned __int64 v584; // x10
  __int64 v585; // x9
  __int64 v586; // x14
  __int128 v587; // q1
  int v588; // t1
  unsigned int v589; // w19
  unsigned int n13_1; // w20
  float v591; // s11
  float v592; // s0
  long double v593; // q0
  float v594; // s10
  float v595; // s12
  char *v596; // x25
  unsigned __int64 v597; // x26
  unsigned __int64 v598; // x9
  __int64 v599; // x22
  unsigned __int64 v600; // x24
  __int64 v601; // x0
  char *v602; // x9
  float *v603; // x8
  unsigned __int64 n0x84; // x9
  float *v1163_5; // x10
  float *v606; // x9
  __int64 v607; // t1
  char *v608; // x10
  unsigned __int64 v1163_4; // x16
  bool v610; // cf
  unsigned __int64 v611; // x15
  bool v612; // w10
  bool v613; // cf
  bool v614; // w11
  bool v615; // cf
  int32x4_t *v616; // x13
  float *v617; // x14
  unsigned __int64 v618; // x11
  __int64 v619; // x15
  int32x4_t v620; // q0
  int32x4_t v621; // q1
  int32x4_t v622; // q5
  unsigned int v1091_1; // w8
  float v624; // s0
  unsigned int n13_2; // w20
  float v626; // s11
  float v627; // s9
  float v628; // s0
  long double v629; // q0
  float v630; // s10
  float v631; // s12
  char *v632; // x24
  unsigned __int64 v633; // x25
  unsigned __int64 v634; // x9
  __int64 v635; // x22
  unsigned __int64 v636; // x26
  char *v637; // x9
  float *v638; // x8
  unsigned __int64 n0x264_1; // x9
  float *v1163_7; // x9
  float *v641; // x10
  __int64 v642; // t1
  float *v643; // x10
  char *v644; // x15
  unsigned __int64 v645; // x11
  __int64 v646; // x14
  bool v647; // w13
  unsigned __int64 v648; // x12
  unsigned __int64 v649; // x15
  __int64 v650; // x13
  char *v651; // x11
  unsigned __int64 v1163_6; // x17
  char *v653; // x16
  unsigned __int64 v654; // x15
  bool v655; // cf
  unsigned __int64 v656; // x13
  bool v657; // w11
  bool v658; // cf
  bool v659; // w10
  bool v660; // cf
  long double *v661; // x13
  float *v662; // x14
  unsigned __int64 v663; // x11
  __int64 v664; // x15
  long double v665; // q1
  __int128 v666; // q5
  float *v1162_11; // x2
  float v668; // s19
  float v669; // s21
  float v670; // s20
  float v671; // s22
  float v672; // s23
  float v673; // s1
  float v674; // s2
  float v675; // s3
  unsigned __int64 n0x23_1; // x9
  float *v1162_9; // x8
  float32x4_t v678; // q4
  float32x4_t v679; // q5
  float32x4_t v680; // q6
  float32x4_t v681; // q7
  float32x4_t v682; // q16
  float32x4_t v683; // q17
  float *v1162_10; // x11
  float32x4_t v685; // q18
  unsigned __int64 v686; // x9
  __int64 v687; // x12
  float32x4_t v688; // q22
  float32x4_t v689; // q23
  float32x4_t v690; // q25
  float32x4_t v691; // q24
  float v692; // s6
  float v693; // s4
  float v694; // s5
  float v695; // s7
  __int128 v696; // q0
  char *v1171_9; // x0
  unsigned __int64 v698; // x1
  int v1092_1; // w9
  int v700; // w26
  char *v1172_1; // x28
  int v702; // w27
  int v703; // w24
  int v704; // w25
  char *v1171_3; // x22
  char *v706; // x20
  unsigned __int64 v707; // x23
  unsigned __int64 v708; // x8
  unsigned __int64 v709; // x19
  int *v1162_2; // x8
  int *v1172_2; // x28
  unsigned __int64 v712; // x9
  __int64 v713; // x11
  __int64 v714; // x13
  long double *v715; // x11
  int *v716; // x12
  __int128 v717; // q1
  int v718; // t1
  int v719; // w23
  char *v720; // x20
  __int64 v721; // x27
  unsigned __int64 v722; // x22
  unsigned __int64 v723; // x8
  unsigned __int64 v724; // x19
  int *v1171_12; // x8
  int *v1171_4; // x9
  int *v727; // x13
  long double *v728; // x12
  unsigned __int64 v729; // x10
  __int64 v730; // x9
  __int64 v731; // x14
  __int128 v732; // q1
  int v733; // t1
  int v1093_1; // w10
  int v735; // w26
  char *v1172_3; // x28
  int v737; // w27
  int v738; // w24
  int v739; // w25
  char *v1171_5; // x22
  char *v741; // x20
  unsigned __int64 v742; // x23
  unsigned __int64 v743; // x8
  unsigned __int64 v744; // x19
  int *v1162_3; // x8
  int *v1172_4; // x28
  unsigned __int64 v747; // x9
  __int64 v748; // x11
  __int64 v749; // x13
  long double *v750; // x11
  int *v751; // x12
  __int128 v752; // q1
  int v753; // t1
  int v754; // w23
  char *v755; // x20
  __int64 v756; // x27
  unsigned __int64 v757; // x22
  unsigned __int64 v758; // x8
  unsigned __int64 v759; // x19
  int *v1171_11; // x8
  int *v1171_6; // x9
  int *v762; // x13
  long double *v763; // x12
  unsigned __int64 v764; // x10
  __int64 v765; // x9
  __int64 v766; // x14
  __int128 v767; // q1
  int v768; // t1
  int v1094_1; // w10
  int v770; // w26
  char *v1172_5; // x28
  int v772; // w27
  int v773; // w24
  int v774; // w25
  char *v1171_7; // x22
  char *v776; // x20
  unsigned __int64 v777; // x23
  unsigned __int64 v778; // x8
  unsigned __int64 v779; // x19
  int *v1162_4; // x8
  int *v1172_6; // x28
  unsigned __int64 v782; // x9
  __int64 v783; // x11
  __int64 v784; // x13
  long double *v785; // x11
  int *v786; // x12
  __int128 v787; // q1
  int v788; // t1
  int v789; // w23
  char *v790; // x20
  __int64 v791; // x27
  unsigned __int64 v792; // x22
  unsigned __int64 v793; // x8
  unsigned __int64 v794; // x19
  int *v1171_10; // x8
  int *v1171_8; // x9
  int *v797; // x13
  long double *v798; // x12
  unsigned __int64 v799; // x10
  __int64 v800; // x9
  __int64 v801; // x14
  __int128 v802; // q1
  int v803; // t1
  float *v1162_7; // x2
  float v805; // s19
  float v806; // s21
  float v807; // s20
  float v808; // s22
  float v809; // s23
  float v810; // s1
  float v811; // s2
  float v812; // s3
  unsigned __int64 n0x23; // x9
  float *v1162_5; // x8
  float32x4_t v815; // q4
  float32x4_t v816; // q5
  float32x4_t v817; // q6
  float32x4_t v818; // q7
  float32x4_t v819; // q16
  float32x4_t v820; // q17
  float *v1162_6; // x11
  float32x4_t v822; // q18
  unsigned __int64 v823; // x9
  __int64 v824; // x12
  float32x4_t v825; // q22
  float32x4_t v826; // q23
  float32x4_t v827; // q25
  float32x4_t v828; // q24
  float v829; // s6
  float v830; // s4
  float v831; // s5
  float v832; // s7
  __int128 v833; // q0
  __int64 v1161_2; // x0
  __int64 v835; // x21
  __int64 v836; // x0
  __int64 v837; // x0
  unsigned __int64 v838; // x13
  unsigned __int64 v839; // x11
  bool v841; // w12
  unsigned __int64 v842; // x14
  bool v843; // cf
  unsigned __int64 v844; // x11
  char v845; // w13
  bool v846; // cf
  float32x4_t v847; // q16
  float32x4_t v848; // q17
  float32x4_t v849; // q18
  float32x4_t v850; // q19
  unsigned __int64 v851; // x12
  float32x4_t v852; // q20
  float32x4_t v853; // q21
  const float *v854; // x13
  float32x4_t v855; // q22
  float32x4_t v856; // q23
  float *v857; // x14
  float32x4_t v858; // q24
  float32x4_t v859; // q25
  float32x4_t v860; // q26
  float32x4_t v861; // q30
  float32x4_t v862; // q31
  float32x4_t v863; // q9
  float32x4_t v864; // q8
  float32x4_t v865; // q9
  float32x4_t v866; // q30
  float32x4_t v867; // q31
  float32x4_t v868; // q8
  float32x4_t v869; // q9
  float32x4_t v870; // q31
  float32x4_t v871; // q8
  int v872; // w28
  _DWORD *v1151_2; // x26
  int v874; // w23
  unsigned __int64 v1162_26; // x8
  int v876; // w19
  _DWORD *v1162_13; // x20
  char *v878; // x25
  __int64 v879; // x20
  unsigned __int64 v880; // x22
  unsigned __int64 v881; // x8
  unsigned __int64 v882; // x24
  _DWORD *v883; // x10
  char *v884; // x8
  unsigned __int64 n0x9C; // x8
  _DWORD *v1151_3; // x8
  _DWORD *v887; // x9
  int v888; // t1
  int v889; // w24
  _DWORD *v1162_15; // x25
  char *v891; // x27
  __int64 v892; // x25
  unsigned __int64 v893; // x22
  unsigned __int64 v894; // x8
  unsigned __int64 v895; // x26
  _DWORD *v896; // x10
  char *v897; // x8
  unsigned __int64 n0x9C_1; // x8
  _DWORD *v1162_12; // x8
  _DWORD *v900; // x9
  int v901; // t1
  int v902; // w19
  _DWORD *v1162_17; // x26
  char *v904; // x27
  __int64 v905; // x26
  unsigned __int64 v906; // x22
  unsigned __int64 v907; // x8
  unsigned __int64 v908; // x20
  _DWORD *v909; // x10
  char *v910; // x8
  unsigned __int64 n0x9C_2; // x8
  _DWORD *v1162_14; // x8
  _DWORD *v913; // x9
  int v914; // t1
  _DWORD *v1162_19; // x20
  char *v916; // x27
  __int64 v917; // x20
  unsigned __int64 v918; // x22
  unsigned __int64 v919; // x8
  unsigned __int64 v920; // x25
  _DWORD *v921; // x10
  char *v922; // x8
  unsigned __int64 n0x9C_3; // x8
  _DWORD *v1162_16; // x8
  _DWORD *v925; // x9
  int v926; // t1
  int v927; // w27
  _DWORD *v1162_21; // x24
  char *v929; // x26
  __int64 v930; // x24
  unsigned __int64 v931; // x22
  unsigned __int64 v932; // x8
  unsigned __int64 v933; // x25
  _DWORD *v934; // x10
  char *v935; // x8
  unsigned __int64 n0x9C_4; // x8
  _DWORD *v1162_18; // x8
  _DWORD *v938; // x9
  int v939; // t1
  char *v940; // x25
  __int64 v941; // x26
  unsigned __int64 v942; // x22
  unsigned __int64 v943; // x8
  unsigned __int64 v944; // x20
  _DWORD *v945; // x10
  char *v946; // x8
  unsigned __int64 n0x9C_5; // x8
  _DWORD *v1162_20; // x9
  _DWORD *v949; // x8
  int v950; // t1
  _DWORD *v951; // x20
  _DWORD *v952; // x25
  _DWORD *v953; // x26
  _DWORD *v954; // x20
  _DWORD *v955; // x24
  _DWORD *v956; // x26
  unsigned __int64 v957; // x11
  long double *v958; // x13
  __int64 v959; // x11
  __int64 v960; // x9
  __int64 v961; // x14
  _OWORD *v962; // x10
  __int128 v963; // q1
  unsigned __int64 v964; // x11
  long double *v965; // x13
  __int64 v966; // x11
  __int64 v967; // x9
  __int64 v968; // x14
  _OWORD *v969; // x10
  __int128 v970; // q1
  unsigned __int64 v971; // x11
  long double *v972; // x13
  __int64 v973; // x11
  __int64 v974; // x9
  __int64 v975; // x14
  _OWORD *v976; // x10
  __int128 v977; // q1
  unsigned __int64 v978; // x11
  long double *v979; // x13
  __int64 v980; // x11
  __int64 v981; // x9
  __int64 v982; // x14
  _OWORD *v983; // x10
  __int128 v984; // q1
  unsigned __int64 v985; // x11
  long double *v986; // x13
  __int64 v987; // x11
  __int64 v988; // x9
  __int64 v989; // x14
  _OWORD *v990; // x10
  __int128 v991; // q1
  unsigned __int64 v992; // x11
  long double *v993; // x13
  __int64 v994; // x11
  __int64 v995; // x8
  __int64 v996; // x14
  _OWORD *v997; // x10
  __int128 v998; // q1
  __int64 v999; // x0
  __int64 v1000; // x1
  __int128 v1001; // q0
  __int64 v1002; // x8
  __int64 v1003; // x0
  __int64 v1004; // x13
  bool v1005; // w12
  float32x4_t v1006; // q16
  float32x4_t v1007; // q17
  float32x4_t v1008; // q18
  float32x4_t v1009; // q19
  unsigned __int64 v1010; // x12
  float32x4_t v1011; // q20
  float32x4_t v1012; // q21
  float *v1013; // x13
  float32x4_t v1014; // q22
  float32x4_t v1015; // q23
  float32x4_t v1016; // q24
  float32x4_t v1017; // q25
  float32x4_t v1018; // q26
  float32x4_t v1019; // q30
  float32x4_t v1020; // q31
  float32x4_t v1021; // q9
  float32x4_t v1022; // q8
  float32x4_t v1023; // q9
  float32x4_t v1024; // q30
  float32x4_t v1025; // q31
  float32x4_t v1026; // q8
  float32x4_t v1027; // q9
  float32x4_t v1028; // q31
  float32x4_t v1029; // q8
  unsigned __int64 v1030; // x8
  __int64 v1031; // x0
  __int64 v1032; // x19
  __int64 v1033; // x20
  __int64 v1034; // x0
  __int64 v1035; // x0
  __int64 v1036; // x8
  __int64 v1037; // x21
  __int64 v1038; // x0
  __int64 v1039; // x8
  unsigned int *v1040; // x20
  unsigned int *v1041; // x19
  unsigned int *v1042; // x0
  __int64 v1043; // x19
  __int64 v1044; // x0
  __int64 v1045; // x0
  __int64 v1046; // x0
  __int64 v1047; // x0
  __int64 v1048; // x0
  __int64 v1049; // x0
  __int64 v1050; // x20
  unsigned int *v1051; // x21
  __int64 v1052; // x21
  __int64 v1053; // x0
  __int64 v1054; // x0
  __int64 v1055; // x8
  __int64 v1056; // x22
  __int64 v1057; // x0
  __int64 v1058; // x8
  unsigned int *v1059; // x20
  unsigned int *v1060; // x0
  __int64 v1061; // [xsp+0h] [xbp-450h]
  unsigned __int64 StatusReg; // [xsp+8h] [xbp-448h]
  float v1063; // [xsp+10h] [xbp-440h]
  float v1064; // [xsp+20h] [xbp-430h]
  float v1065; // [xsp+30h] [xbp-420h]
  float v1066; // [xsp+30h] [xbp-420h]
  int32x2_t v1067; // [xsp+50h] [xbp-400h]
  unsigned __int64 v1068; // [xsp+50h] [xbp-400h]
  float v1069; // [xsp+60h] [xbp-3F0h]
  float v1070; // [xsp+60h] [xbp-3F0h]
  int32x2_t v1071; // [xsp+60h] [xbp-3F0h]
  __int64 v1072; // [xsp+70h] [xbp-3E0h]
  float v1073; // [xsp+80h] [xbp-3D0h]
  float v1074; // [xsp+80h] [xbp-3D0h]
  __int64 v1075; // [xsp+80h] [xbp-3D0h]
  int32x2_t v1076; // [xsp+80h] [xbp-3D0h]
  int32x2_t v1077; // [xsp+80h] [xbp-3D0h]
  int v1078; // [xsp+80h] [xbp-3D0h]
  int v1079; // [xsp+80h] [xbp-3D0h]
  float v1080; // [xsp+90h] [xbp-3C0h]
  float v1081; // [xsp+90h] [xbp-3C0h]
  int32x2_t v1082; // [xsp+90h] [xbp-3C0h]
  int32x2_t v1083; // [xsp+90h] [xbp-3C0h]
  int v1084; // [xsp+90h] [xbp-3C0h]
  float v1085; // [xsp+A0h] [xbp-3B0h]
  float v1086; // [xsp+A0h] [xbp-3B0h]
  float v1087; // [xsp+A0h] [xbp-3B0h]
  __int64 v1088; // [xsp+A0h] [xbp-3B0h]
  unsigned int v1089; // [xsp+A0h] [xbp-3B0h]
  int v1090; // [xsp+A0h] [xbp-3B0h]
  unsigned int v1091; // [xsp+A0h] [xbp-3B0h]
  int v1092; // [xsp+A0h] [xbp-3B0h]
  int v1093; // [xsp+A0h] [xbp-3B0h]
  int v1094; // [xsp+A0h] [xbp-3B0h]
  int32x2_t v1095; // [xsp+B0h] [xbp-3A0h]
  long double v1096; // [xsp+C0h] [xbp-390h]
  unsigned __int64 v1097; // [xsp+D0h] [xbp-380h]
  int32x2_t v1098; // [xsp+E0h] [xbp-370h]
  int32x2_t v1099; // [xsp+F0h] [xbp-360h]
  int32x2_t v1100; // [xsp+100h] [xbp-350h]
  int32x2_t v1101; // [xsp+110h] [xbp-340h]
  unsigned int *v1102; // [xsp+120h] [xbp-330h]
  float v1103; // [xsp+130h] [xbp-320h]
  __int64 v1104; // [xsp+130h] [xbp-320h]
  unsigned int v1105; // [xsp+130h] [xbp-320h]
  float v1106; // [xsp+130h] [xbp-320h]
  __int64 v1107; // [xsp+130h] [xbp-320h]
  float v1108; // [xsp+130h] [xbp-320h]
  int v1109; // [xsp+130h] [xbp-320h]
  int v1110; // [xsp+130h] [xbp-320h]
  int v1111; // [xsp+130h] [xbp-320h]
  int v1112; // [xsp+130h] [xbp-320h]
  float v1113; // [xsp+148h] [xbp-308h] BYREF
  float v1114; // [xsp+14Ch] [xbp-304h] BYREF
  float v1115; // [xsp+150h] [xbp-300h] BYREF
  float v1116; // [xsp+154h] [xbp-2FCh] BYREF
  float v1117; // [xsp+158h] [xbp-2F8h] BYREF
  float v1118; // [xsp+15Ch] [xbp-2F4h] BYREF
  float v1119; // [xsp+160h] [xbp-2F0h] BYREF
  float v1120; // [xsp+164h] [xbp-2ECh] BYREF
  float v1121; // [xsp+168h] [xbp-2E8h] BYREF
  float v1122; // [xsp+16Ch] [xbp-2E4h] BYREF
  float v1123; // [xsp+170h] [xbp-2E0h] BYREF
  float v1124; // [xsp+174h] [xbp-2DCh] BYREF
  float v1125; // [xsp+178h] [xbp-2D8h] BYREF
  float v1126; // [xsp+17Ch] [xbp-2D4h] BYREF
  __int128 v1127; // [xsp+180h] [xbp-2D0h]
  __int128 v1128; // [xsp+190h] [xbp-2C0h] BYREF
  __int64 v1129; // [xsp+1A0h] [xbp-2B0h]
  __int64 v1130; // [xsp+1A8h] [xbp-2A8h] BYREF
  __int64 v1131; // [xsp+1B0h] [xbp-2A0h]
  __int64 v1132; // [xsp+1B8h] [xbp-298h]
  __int64 v1133; // [xsp+1C0h] [xbp-290h] BYREF
  __int64 v1134; // [xsp+1C8h] [xbp-288h]
  __int64 v1135; // [xsp+1D0h] [xbp-280h]
  __int64 v1136; // [xsp+1D8h] [xbp-278h] BYREF
  __int64 v1137; // [xsp+1E0h] [xbp-270h]
  __int64 v1138; // [xsp+1E8h] [xbp-268h]
  __int64 v1139; // [xsp+1F0h] [xbp-260h] BYREF
  __int64 v1140; // [xsp+1F8h] [xbp-258h]
  __int64 v1141; // [xsp+200h] [xbp-250h]
  __int64 v1142; // [xsp+208h] [xbp-248h] BYREF
  __int64 v1143; // [xsp+210h] [xbp-240h]
  __int64 v1144; // [xsp+218h] [xbp-238h]
  __int128 v1145; // [xsp+220h] [xbp-230h] BYREF
  unsigned __int64 v1146; // [xsp+230h] [xbp-220h]
  unsigned int *v1147; // [xsp+238h] [xbp-218h] BYREF
  unsigned int *v1148; // [xsp+240h] [xbp-210h]
  __int64 v1149; // [xsp+248h] [xbp-208h]
  _OWORD v1150[2]; // [xsp+250h] [xbp-200h] BYREF
  __int128 v1151; // [xsp+270h] [xbp-1E0h]
  _BYTE v1152[56]; // [xsp+280h] [xbp-1D0h] BYREF
  _BYTE v1153[28]; // [xsp+2B8h] [xbp-198h] BYREF
  unsigned __int32 v1154; // [xsp+2D4h] [xbp-17Ch]
  unsigned __int32 v1155; // [xsp+2D8h] [xbp-178h]
  unsigned __int32 v1156; // [xsp+2DCh] [xbp-174h]
  int v1157; // [xsp+2E0h] [xbp-170h]
  unsigned __int32 v1158; // [xsp+2E4h] [xbp-16Ch]
  unsigned __int32 v1159; // [xsp+2E8h] [xbp-168h]
  int v1160; // [xsp+2ECh] [xbp-164h]
  __int64 v1161; // [xsp+2F0h] [xbp-160h]
  __int128 v1162; // [xsp+300h] [xbp-150h] BYREF
  __int128 v1163; // [xsp+310h] [xbp-140h]
  __int128 v1164; // [xsp+320h] [xbp-130h]
  __int128 v1165; // [xsp+330h] [xbp-120h]
  __int128 v1166; // [xsp+340h] [xbp-110h]
  __int128 v1167; // [xsp+350h] [xbp-100h]
  __int128 v1168; // [xsp+360h] [xbp-F0h]
  __int128 v1169; // [xsp+370h] [xbp-E0h]
  __int128 v1170; // [xsp+380h] [xbp-D0h]
  char *v1171; // [xsp+398h] [xbp-B8h] BYREF
  int *v1172; // [xsp+3A0h] [xbp-B0h]
  unsigned __int64 v1173; // [xsp+3A8h] [xbp-A8h]
  float v1174; // [xsp+3B0h] [xbp-A0h]
  float v1175; // [xsp+3B4h] [xbp-9Ch]
  float v1176; // [xsp+3B8h] [xbp-98h]
  float v1177; // [xsp+3BCh] [xbp-94h]
  float v1178; // [xsp+3C0h] [xbp-90h]
  float v1179; // [xsp+3C4h] [xbp-8Ch]
  float v1180; // [xsp+3C8h] [xbp-88h]
  float v1181; // [xsp+3CCh] [xbp-84h]
  float v1182; // [xsp+3D0h] [xbp-80h]
  float v1183; // [xsp+3D4h] [xbp-7Ch]
  float v1184; // [xsp+3D8h] [xbp-78h]
  float v1185; // [xsp+3DCh] [xbp-74h]
  float v1186; // [xsp+3E0h] [xbp-70h]
  float v1187; // [xsp+3E4h] [xbp-6Ch]
  float v1188; // [xsp+3E8h] [xbp-68h]
  float v1189; // [xsp+3ECh] [xbp-64h]
  float v1190; // [xsp+3F0h] [xbp-60h]
  float v1191; // [xsp+3F4h] [xbp-5Ch]
  __int64 v1192; // [xsp+3F8h] [xbp-58h]
  float32x4x3_t v1193; // 0:q2.16,16:q3.16,32:q4.16
  float32x4x3_t v1194; // 0:q2.16,16:q3.16,32:q4.16
  float32x4x3_t v1195; // 0:q2.16,16:q3.16,32:q4.16
  float32x4x3_t v1196; // 0:q2.16,16:q3.16,32:q4.16
  float32x4x3_t v1197; // 0:q2.16,16:q3.16,32:q4.16
  float32x4x3_t v1198; // 0:q19.16,16:q20.16,32:q21.16
  float32x4x3_t v1199; // 0:q19.16,16:q20.16,32:q21.16
  float32x4x3_t v1200; // 0:q25.16,16:q26.16,32:q27.16
  float32x4x3_t v1201; // 0:q25.16,16:q26.16,32:q27.16
  float32x4x3_t v1202; // 0:q27.16,16:q28.16,32:q29.16
  float32x4x3_t v1203; // 0:q27.16,16:q28.16,32:q29.16

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v1192 = *(_QWORD *)(StatusReg + 40);
  v6 = *a2;
  v7 = a2[1];
  v1148 = 0LL;
  v1147 = 0LL;
  v1149 = 0LL;
  v1145 = 0uLL;
  v1146 = 0LL;
  if ( (unsigned __int64)(v7 - v6) >= 0x4E201 )
  {
    n20000 = 20000LL;
    a2[1] = v6 + 320000;
LABEL_5:
    sub_52A718(&v1147, n20000);
    v9 = (a2[1] - *a2) >> 4;
    goto LABEL_6;
  }
  if ( v7 != v6 )
  {
    n20000 = (unsigned __int64)(v7 - v6) >> 4;
    goto LABEL_5;
  }
  v9 = 0LL;
LABEL_6:
  v1142_1 = sub_52969C(&v1145, v9);
  v17 = *a2;
  v18 = a2[1];
  v1061 = v1061_1;
  v1143 = 0LL;
  v1142 = 0LL;
  v1144 = 0LL;
  v1139 = 0LL;
  v1140 = 0LL;
  v1141 = 0LL;
  v1136 = 0LL;
  v1137 = 0LL;
  v1138 = 0LL;
  v1133 = 0LL;
  v1134 = 0LL;
  v1135 = 0LL;
  v1130 = 0LL;
  v1131 = 0LL;
  v1132 = 0LL;
  if ( v18 != v17 )
  {
    v19 = 0LL;
    v20 = 0LL;
    v21 = 0LL;
    do
    {
      v22 = (__int64 *)(v17 + v20);
      v23 = *v22;
      v24 = v22[1];
      v25 = &v1147[v19];
      *((_QWORD *)v25 + 63) = v23;
      *((_QWORD *)v25 + 64) = v24;
      *(_QWORD *)&v1150[0] = v25;
      *((_QWORD *)&v1150[0] + 1) = 256LL;
      *(_QWORD *)&v1162 = v23;
      *((_QWORD *)&v1162 + 1) = 256LL;
      sub_C89DD0(270LL, MEMORY[0xE353D0], v1150, 1LL, &v1162, 1LL, 0LL);
      *((_QWORD *)&v1150[0] + 1) = 208LL;
      *(_QWORD *)&v1162 = v24;
      *((_QWORD *)&v1162 + 1) = 208LL;
      *(_QWORD *)&v1150[0] = &v1147[v19 + 64];
      v1142_1 = sub_C89DD0(270LL, MEMORY[0xE353D0], v1150, 1LL, &v1162, 1LL, 0LL);
      v17 = *a2;
      ++v21;
      v19 += 248LL;
      v20 += 16LL;
    }
    while ( v21 < (a2[1] - *a2) >> 4 );
  }
  v1147_1 = v1147;
  v1148_1 = v1148;
  if ( v1147 == v1148 )
  {
    v1129_1 = *((_QWORD *)a3 + 2);
    v1128 = *a3;
    v1129 = v1129_1;
  }
  else
  {
    n0x3DF = (char *)v1148 - (char *)v1147 - 992;
    v1147_2 = v1147;
    if ( n0x3DF <= 0x3DF )
      goto LABEL_1100;
    v1147_3 = v1147;
    v31 = n0x3DF / 0x3E0 + 1;
    v1147_2 = &v1147[248 * (v31 & 0xFFFFFFFFFFFFFELL)];
    v32 = v31 & 0xFFFFFFFFFFFFFELL;
    do
    {
      v33 = *((_BYTE *)v1147_3 + 1136);
      v32 -= 2LL;
      v34 = v1147_3[38];
      *((_BYTE *)v1147_3 + 468) = *((_BYTE *)v1147_3 + 144);
      v35 = v1147_3[286];
      *((_BYTE *)v1147_3 + 1460) = v33;
      v1147_3[116] = v34;
      v1147_3[364] = v35;
      v1147_3 += 496;
    }
    while ( v32 );
    if ( v31 != (v31 & 0xFFFFFFFFFFFFFELL) )
    {
LABEL_1100:
      do
      {
        v36 = v1147_2[38];
        *((_BYTE *)v1147_2 + 468) = *((_BYTE *)v1147_2 + 144);
        v1147_2[116] = v36;
        v1147_2 += 248;
      }
      while ( v1147_2 != v1148_1 );
    }
    v1129_2 = *((_QWORD *)a3 + 2);
    v1128 = *a3;
    v1129 = v1129_2;
    if ( v1147_1 != v1148_1 )
    {
      while ( 1 )
      {
        v1142_1 = sub_52D590(&v1128, v1147_1);
        if ( (v1142_1 & 1) != 0 )
          break;
        v1147_1 += 248;
        if ( v1147_1 == v1148_1 )
        {
          v1147_1 = v1148_1;
          goto LABEL_26;
        }
      }
    }
  }
  if ( v1147_1 != v1148_1 )
  {
    for ( i = v1147_1 + 248; i != v1148_1; i += 248 )
    {
      v1142_1 = sub_52D590(&v1128, i);
      if ( (v1142_1 & 1) == 0 )
      {
        v1142_1 = sub_52B1C8(v1147_1, i);
        v1147_1 += 248;
      }
    }
  }
LABEL_26:
  v1148_2 = v1148;
  if ( v1147_1 == v1148 )
  {
    v1147_4 = v1147;
    if ( v1147 != v1147_1 )
    {
LABEL_31:
      v42 = v1147_4 + 212;
      do
      {
        n6 = *(v42 - 96);
        if ( n6 == 4 )
        {
          v43 = *(_QWORD *)(v42 - 169);
          *(_OWORD *)(v42 - 94) = *(_OWORD *)(v42 - 173);
          v44 = *(v42 - 167);
          *((_QWORD *)v42 - 45) = v43;
          *(v42 - 88) = v44;
          v45 = *((_QWORD *)v42 - 83);
          *(_QWORD *)&v1150[0] = v42 - 82;
          *((_QWORD *)&v1150[0] + 1) = 88LL;
          *(_QWORD *)&v1162 = v45;
          *((_QWORD *)&v1162 + 1) = 88LL;
          v1142_1 = sub_C89DD0(270LL, MEMORY[0xE353D0], v1150, 1LL, &v1162, 1LL, 0LL);
        }
        else if ( n6 == 6 )
        {
          v48 = *((_QWORD *)v42 - 86);
          *(_QWORD *)&v1150[0] = v42;
          *((_QWORD *)&v1150[0] + 1) = 136LL;
          *(_QWORD *)&v1162 = v48;
          *((_QWORD *)&v1162 + 1) = 136LL;
          v1142_1 = sub_C89DD0(270LL, MEMORY[0xE353D0], v1150, 1LL, &v1162, 1LL, 0LL);
        }
        v1147_5 = v42 + 36;
        v42 += 248;
      }
      while ( v1147_5 != v1147_1 );
      v1147_4 = v1147;
      v1147_1 = v1148;
      if ( v1147 == v1148 )
      {
LABEL_38:
        if ( v1147_4 != v1147_1 )
          goto LABEL_45;
LABEL_93:
        if ( v1147_4 != v1147_1 )
          goto LABEL_94;
LABEL_77:
        if ( v1147_1 != v1147_4 )
          goto LABEL_105;
        goto LABEL_972;
      }
      goto LABEL_83;
    }
  }
  else
  {
    while ( v1148_2 != v1147_1 )
    {
      v1148_2 -= 248;
      v1142_1 = sub_52B114(v1148_2);
    }
    v1147_4 = v1147;
    v1148 = v1147_1;
    if ( v1147 != v1147_1 )
      goto LABEL_31;
  }
  if ( v1147_4 == v1147_1 )
    goto LABEL_38;
  do
  {
LABEL_83:
    if ( v1147_4[116] == 4 )
    {
      v99 = *((_QWORD *)v1147_4 + 76);
      v100 = *((unsigned __int8 *)v1147_4 + 591);
      v1171_1 = (char *)*((_QWORD *)v1147_4 + 74);
      v102 = 0xCCCCCCCCCCCCCCCDLL * ((*((_QWORD *)v1147_4 + 77) - v99) >> 2);
      if ( v100 <= v102 )
      {
        if ( v100 < v102 )
          *((_QWORD *)v1147_4 + 77) = v99 + 20LL * *((unsigned __int8 *)v1147_4 + 591);
      }
      else
      {
        v1142_1 = sub_52B5B0(v1147_4 + 152, v100 - v102);
      }
      if ( (_DWORD)v100 )
      {
        v103 = 0LL;
        v104 = 20 * v100;
        do
        {
          *(_QWORD *)((char *)v1150 + 12) = 0LL;
          *(_QWORD *)&v1162 = v1150;
          *((_QWORD *)&v1162 + 1) = 20LL;
          v1171 = v1171_1;
          v1172 = (_DWORD *)(&xmmword_10 + 4);
          v1142_1 = sub_C89DD0(270LL, MEMORY[0xE353D0], &v1162, 1LL, &v1171, 1LL, 0LL);
          v1171_1 += 20;
          v105 = *((_QWORD *)v1147_4 + 76) + v103;
          v103 += 20LL;
          *(_OWORD *)v105 = v1150[0];
          *(_DWORD *)(v105 + 16) = v1150[1];
        }
        while ( v104 != v103 );
      }
    }
    v1147_4 += 248;
  }
  while ( v1147_4 != v1147_1 );
  v1147_4 = v1147;
  v1147_1 = v1148;
  if ( v1147 == v1148 )
    goto LABEL_93;
  do
  {
LABEL_45:
    n5 = v1147_4[116];
    if ( n5 == 5 )
    {
      v60 = *(_QWORD *)(v1147_4 + 43);
      v1171_2 = (char *)*((_QWORD *)v1147_4 + 24);
      *(_OWORD *)(v1147_4 + 118) = *(_OWORD *)(v1147_4 + 39);
      v62 = v1147_4[45];
      v63 = MEMORY[0xE353D0];
      *((_QWORD *)v1147_4 + 61) = v60;
      v1147_4[124] = v62;
      *(_QWORD *)&v1150[0] = 0LL;
      DWORD2(v1150[0]) = 0;
      *(_QWORD *)&v1152[32] = 0LL;
      *(_DWORD *)&v1152[40] = 0;
      v1152[44] = 0;
      v1150[1] = 0uLL;
      LODWORD(v1151) = 0;
      *((_QWORD *)&v1151 + 1) = 0LL;
      *(_QWORD *)v1152 = 0LL;
      *(_QWORD *)&v1162 = v1150;
      *((_QWORD *)&v1162 + 1) = 96LL;
      v1171 = v1171_2;
      v1172 = (int *)&xmmword_60;
      v1142_1 = sub_C89DD0(270LL, v63, &v1162, 1LL, &v1171, 1LL, 0LL);
      v11 = v1150[1];
      v1096_1 = *(long double *)&v1152[8];
      *((_OWORD *)v1147_4 + 44) = v1150[0];
      *((_OWORD *)v1147_4 + 45) = v11;
      v1151_1 = v1151;
      v65 = *(_QWORD *)v1152;
      *(long double *)(v1147_4 + 190) = v1096_1;
      v66 = *(_QWORD *)&v1152[32];
      *((_OWORD *)v1147_4 + 46) = v1151_1;
      *(_QWORD *)&v1151_1 = *(_QWORD *)&v1152[24];
      *((_QWORD *)v1147_4 + 94) = v65;
      v67 = *(_QWORD *)&v1152[37];
      *((_QWORD *)v1147_4 + 98) = v66;
      *((_QWORD *)v1147_4 + 97) = v1151_1;
      *(_QWORD *)((char *)v1147_4 + 789) = v67;
      goto LABEL_44;
    }
    if ( n5 != 4 )
      goto LABEL_44;
    v55 = *((_QWORD *)v1147_4 + 76);
    v56 = *((_QWORD *)v1147_4 + 77);
    if ( v55 == v56 )
    {
      v58 = 0;
      goto LABEL_56;
    }
    n0x14 = v56 - v55 - 20;
    if ( n0x14 < 0x14 )
    {
      v58 = 0;
      v59 = *((_QWORD *)v1147_4 + 76);
      do
      {
LABEL_55:
        v75 = *(unsigned __int8 *)(v59 + 18);
        v59 += 20LL;
        v58 += v75;
      }
      while ( v59 != v56 );
      goto LABEL_56;
    }
    v68 = 0;
    v69 = 0;
    v70 = n0x14 / 0x14 + 1;
    v59 = v55 + 20 * (v70 & 0x1FFFFFFFFFFFFFFELL);
    v71 = (unsigned __int8 *)(v55 + 38);
    v72 = v70 & 0x1FFFFFFFFFFFFFFELL;
    do
    {
      v73 = *(v71 - 20);
      v74 = *v71;
      v71 += 40;
      v72 -= 2LL;
      v68 += v73;
      v69 += v74;
    }
    while ( v72 );
    v58 = v69 + v68;
    if ( v70 != (v70 & 0x1FFFFFFFFFFFFFFELL) )
      goto LABEL_55;
LABEL_56:
    v76 = *((_QWORD *)v1147_4 + 79);
    v77 = v58;
    v78 = *((_QWORD *)v1147_4 + 81) - v76;
    if ( v78 < v58 )
    {
      v79 = *((_QWORD *)v1147_4 + 80);
      v80 = sub_C83A84(v58);
      n8 = v79 - v76;
      v82 = v80 + v79 - v76;
      v83 = v82;
      if ( v79 == v76 )
        goto LABEL_74;
      v83 = v80;
      if ( n8 < 8 )
      {
        v84 = v80 + v79 - v76;
        goto LABEL_72;
      }
      v84 = v80 + v79 - v76;
      if ( (unsigned __int64)(v76 - v80) < 0x20 )
        goto LABEL_72;
      if ( n8 >= 0x20 )
      {
        n8_1 = n8 & 0xFFFFFFFFFFFFFFE0LL;
        v86 = (__int128 *)(v79 - 16);
        v87 = (_OWORD *)(v80 + n8 - 16);
        v88 = n8 & 0xFFFFFFFFFFFFFFE0LL;
        do
        {
          v90 = *(v86 - 1);
          v89 = *v86;
          v88 -= 32LL;
          v86 -= 2;
          *(v87 - 1) = v90;
          *v87 = v89;
          v87 -= 2;
        }
        while ( v88 );
        if ( n8 == n8_1 )
        {
LABEL_74:
          *((_QWORD *)v1147_4 + 79) = v83;
          *((_QWORD *)v1147_4 + 80) = v82;
          *((_QWORD *)v1147_4 + 81) = v80 + v77;
          if ( v76 )
            sub_C83B3C(v76, v78);
          goto LABEL_40;
        }
        if ( (n8 & 0x18) == 0 )
        {
          v84 = v82 - n8_1;
          v79 -= n8_1;
          goto LABEL_72;
        }
      }
      else
      {
        n8_1 = 0LL;
      }
      v91 = v79 - n8_1;
      v92 = v79 - n8_1 - v76;
      v79 -= n8 & 0xFFFFFFFFFFFFFFF8LL;
      v84 = v82 - (n8 & 0xFFFFFFFFFFFFFFF8LL);
      v93 = n8_1 - (n8 & 0xFFFFFFFFFFFFFFF8LL);
      v94 = (__int64 *)(v91 - 8);
      v95 = (_QWORD *)(v80 + v92 - 8);
      do
      {
        v96 = *v94--;
        v93 += 8LL;
        *v95-- = v96;
      }
      while ( v93 );
      if ( n8 == (n8 & 0xFFFFFFFFFFFFFFF8LL) )
        goto LABEL_74;
LABEL_72:
      v97 = (_BYTE *)(v84 - 1);
      do
      {
        v98 = *(_BYTE *)--v79;
        *v97-- = v98;
      }
      while ( v79 != v76 );
      goto LABEL_74;
    }
LABEL_40:
    v49 = *((_WORD *)v1147_4 + 294);
    v50 = v49;
    v51 = v49 & 0x7FFF;
    v52 = *((_QWORD *)v1147_4 + 74)
        + 20LL * *((unsigned __int8 *)v1147_4 + 591)
        + 12LL * *((unsigned __int8 *)v1147_4 + 590)
        + 2 * v51;
    if ( v50 >= 0 )
      v53 = 0LL;
    else
      v53 = 4 * v51;
    v1142_1 = sub_529880(v52 + 3LL * *((unsigned __int8 *)v1147_4 + 590) + v53, v77, v1147_4 + 158, &v1130);
LABEL_44:
    v1147_4 += 248;
  }
  while ( v1147_4 != v1147_1 );
  v1147_4 = v1147;
  v1147_1 = v1148;
  if ( v1147 == v1148 )
    goto LABEL_77;
LABEL_94:
  v106 = v1147_4 + 239;
  do
  {
    v108 = *(v106 - 123);
    switch ( v108 )
    {
      case 4:
        v1142_1 = sub_529B2C(
                    *(_QWORD *)(v106 - 91) + 20LL * *((unsigned __int8 *)v106 - 365),
                    *((unsigned __int8 *)v106 - 366),
                    v106 - 39,
                    &v1142);
        break;
      case 6:
        v1142_1 = sub_52A38C(*(_QWORD *)(v106 - 7), *v106, v106 - 33, &v1133);
        break;
      case 5:
        v109 = *((_BYTE *)v106 - 160);
        sub_529B2C(*(_QWORD *)(v106 - 53), *(v106 - 56), v106 - 39, &v1142);
        v110 = *(_QWORD *)(v106 - 51);
        v111 = 3 * *(v106 - 55);
        if ( (v109 & 2) != 0 )
          v1142_1 = sub_529EA4(v110, v111, v106 - 69, &v1136);
        else
          v1142_1 = sub_52A118(v110, v111, v106 - 75, &v1139);
        break;
    }
    v1147_6 = v106 + 9;
    v106 += 248;
  }
  while ( v1147_6 != v1147_1 );
  v1147_1 = v1148;
  v1147_4 = v1147;
  if ( v1148 == v1147 )
    goto LABEL_972;
LABEL_105:
  v112 = 0LL;
  while ( 2 )
  {
    v113 = &v1147_4[248 * v112];
    if ( v113[116] == 5 )
    {
      v114 = (uint16x8_t *)*((_QWORD *)v113 + 85);
      v115 = (unsigned __int16 *)*((_QWORD *)v113 + 86);
      if ( v114 != (uint16x8_t *)v115 )
      {
        v116 = (uint32x4_t *)*((_QWORD *)v113 + 82);
        v117 = ((char *)v115 - (char *)v114) >> 1;
        v118 = (__int64)(*((_QWORD *)v113 + 83) - (_QWORD)v116) >> 2;
        if ( v117 <= v118 )
        {
          if ( v117 < v118 )
            *((_QWORD *)v113 + 83) = (char *)v116 + 4 * v117;
        }
        else
        {
          sub_52C770(v113 + 164, v117 - v118);
          v114 = (uint16x8_t *)*((_QWORD *)v113 + 85);
          v115 = (unsigned __int16 *)*((_QWORD *)v113 + 86);
          v116 = (uint32x4_t *)*((_QWORD *)v113 + 82);
        }
        if ( v114 != (uint16x8_t *)v115 )
        {
          n0x1E = (char *)v115 - (char *)v114 - 2;
          if ( n0x1E < 0x1E )
          {
            v120 = v116;
            v121 = (unsigned __int16 *)v114;
            goto LABEL_120;
          }
          v122 = v114 + 1;
          v123 = (n0x1E >> 1) + 1;
          v120 = (uint32x4_t *)((char *)v116 + 4 * (v123 & 0xFFFFFFFFFFFFFFF0LL));
          v121 = (unsigned __int16 *)v114 + (v123 & 0xFFFFFFFFFFFFFFF0LL);
          v124 = v116 + 2;
          v125 = v123 & 0xFFFFFFFFFFFFFFF0LL;
          do
          {
            v126 = v122[-1];
            v127 = *v122;
            v125 -= 16LL;
            v122 += 2;
            v124[-2] = vmovl_u16((uint16x4_t)v126.n128_u64[0]);
            v124[-1] = vmovl_high_u16(v126);
            *v124 = vmovl_u16((uint16x4_t)v127.n128_u64[0]);
            v124[1] = vmovl_high_u16(v127);
            v124 += 4;
          }
          while ( v125 );
          if ( v123 != (v123 & 0xFFFFFFFFFFFFFFF0LL) )
          {
            do
            {
LABEL_120:
              v128 = *v121++;
              v120->n128_u32[0] = v128;
              v120 = (uint32x4_t *)((char *)v120 + 4);
            }
            while ( v121 != v115 );
          }
        }
        *((_QWORD *)v113 + 86) = v114;
        v1142_1 = sub_52A600(v113 + 170);
        v1147_1 = v1148;
        v1147_4 = v1147;
      }
    }
    if ( 0xEF7BDEF7BDEF7BDFLL * (((char *)v1147_1 - (char *)v1147_4) >> 5) > ++v112 )
      continue;
    break;
  }
  if ( v1147_1 != v1147_4 )
  {
    v1072_1 = 0LL;
    while ( 1 )
    {
      v1072 = v1072_1;
      v1102_1 = &v1147_4[248 * v1072_1];
      v131 = *((float *)v1102_1 + 31);
      LODWORD(v16) = v1102_1[103];
      v132 = *((float *)v1102_1 + 34) + *((float *)v1102_1 + 34);
      LODWORD(v1096_1) = v1102_1[100];
      v1102 = v1102_1;
      v133 = *((float *)v1102_1 + 33) + *((float *)v1102_1 + 33);
      v134 = *((float *)v1102_1 + 102);
      *(float *)&v1097_1 = *((float *)v1102_1 + 32) + *((float *)v1102_1 + 32);
      LODWORD(v11) = v1102_1[101];
      v135 = (float)(*(float *)&v16 * *(float *)&v16) + -0.5;
      v136 = *((float *)v1102_1 + 28);
      v137 = *((float *)v1102_1 + 29);
      v138 = v134 * v131;
      v139 = (float)(*(float *)&v1096_1 * v131) + (float)(*(float *)&v16 * v136);
      v140 = *(float *)&v16 * (float)((float)(*(float *)&v11 * v132) - (float)(v134 * v133));
      v141 = *(float *)&v16 * (float)((float)(*(float *)&v1096_1 * v133) - (float)(*(float *)&v11 * *(float *)&v1097_1));
      v142 = (float)((float)(*(float *)&v11 * v133) + (float)(*(float *)&v1096_1 * *(float *)&v1097_1))
           + (float)(v134 * v132);
      v143 = (float)(*(float *)&v16 * (float)((float)(v134 * *(float *)&v1097_1) - (float)(*(float *)&v1096_1 * v132)))
           + (float)(v133 * v135);
      *(float *)&v1097_1 = v140 + (float)(*(float *)&v1097_1 * v135);
      v144 = *((float *)v1102_1 + 30);
      v145 = v141 + (float)(v132 * v135);
      v146 = (float)(*(float *)&v16 * v131) - (float)(*(float *)&v1096_1 * v136);
      v147 = (float)((float)(*(float *)&v11 * v131) + (float)(*(float *)&v16 * v137)) + (float)(v134 * v136);
      v148 = *((float *)v1102_1 + 104);
      v149 = v138 + (float)(*(float *)&v16 * v144);
      *(float *)&v16 = v139 + (float)(*(float *)&v11 * v144);
      v150 = *((float *)v1102_1 + 105);
      v151 = v143 + (float)(*(float *)&v11 * v142);
      v152 = *((float *)v1102_1 + 106);
      *(float *)&v1097_1 = *(float *)&v1097_1 + (float)(*(float *)&v1096_1 * v142);
      v153 = v146 - (float)(*(float *)&v11 * v137);
      v154 = v149 + (float)(*(float *)&v1096_1 * v137);
      *(float *)&v16 = *(float *)&v16 - (float)(v137 * v134);
      v1127 = *(_OWORD *)(v1102_1 + 126);
      *(float *)&v1096_1 = v147 - (float)(v144 * *(float *)&v1096_1);
      n3 = v1102_1[116];
      *(float *)&v11 = v154 - (float)(v136 * *(float *)&v11);
      v1099.n64_u64[0] = *(unsigned __int64 *)&v1096_1;
      v1100.n64_u64[0] = v16;
      *(float *)&v1096_1 = v148 + *(float *)&v1097_1;
      *(float *)&v1097_1 = v153 - (float)(v134 * v144);
      v1101.n64_u64[0] = v11;
      v1095.n64_u64[0] = *(unsigned __int64 *)&v1096_1;
      *(float *)&v1096_1 = v150 + v151;
      v1098.n64_u64[0] = *(unsigned __int64 *)&v1096_1;
      *(float *)&v1096_1 = v152 + (float)(v145 + (float)(v134 * v142));
      v1096 = v1096_1;
      v1097 = v1097_1;
      if ( n3 > 3 )
        break;
      if ( n3 )
      {
        if ( n3 != 2 )
        {
          if ( n3 != 3 )
            goto LABEL_125;
          v1183_1 = *((float *)v1102_1 + 39);
          v1190_1 = *((float *)v1102_1 + 40);
          v1182_1 = *((float *)v1102_1 + 41);
          v1161 = 0LL;
          v159 = (float)(*(float *)&v1097_1 * *(float *)&v1097_1) + -0.5;
          v1152[0] = 0;
          v1182 = v1182_1;
          v1183 = v1183_1;
          v1186 = v1183_1;
          v1190 = v1190_1;
          v1191 = v1182_1;
          v160 = v1099.n64_f32[0] * (float)(v1190_1 * -2.0);
          v161 = v1099.n64_f32[0] * (float)(v1190_1 + v1190_1);
          v1185 = v1182_1;
          v162 = v160 + (float)(*(float *)&v16 * (float)(v1183_1 * -2.0));
          v163 = v160 + (float)(*(float *)&v16 * (float)(v1183_1 + v1183_1));
          v164 = v161 + (float)(*(float *)&v16 * (float)(v1183_1 + v1183_1));
          v165 = *(float *)&v1097_1
               * (float)((float)(*(float *)&v11 * (float)(v1183_1 * -2.0))
                       - (float)(*(float *)&v16 * (float)(v1182_1 * -2.0)));
          v166 = *(float *)&v1097_1
               * (float)((float)(*(float *)&v11 * (float)(v1183_1 + v1183_1))
                       - (float)(*(float *)&v16 * (float)(v1182_1 * -2.0)));
          v167 = v161 + (float)(*(float *)&v16 * (float)(v1183_1 * -2.0));
          v168 = v162 + (float)(*(float *)&v11 * (float)(v1182_1 * -2.0));
          v169 = *(float *)&v1097_1
               * (float)((float)(v1099.n64_f32[0] * (float)(v1182_1 * -2.0))
                       - (float)(*(float *)&v11 * (float)(v1190_1 * -2.0)));
          v170 = v163 + (float)(*(float *)&v11 * (float)(v1182_1 * -2.0));
          v1188 = v1182_1;
          v1189 = -v1183_1;
          v171 = v164 + (float)(*(float *)&v11 * (float)(v1182_1 * -2.0));
          v172 = *(float *)&v1097_1
               * (float)((float)(v1099.n64_f32[0] * (float)(v1182_1 * -2.0))
                       - (float)(*(float *)&v11 * (float)(v1190_1 + v1190_1)));
          v173 = (float)(v166 + (float)((float)(v1190_1 * -2.0) * v159)) + (float)(v1099.n64_f32[0] * v170);
          v174 = -v1183_1;
          v175 = (float)(v169 + (float)((float)(v1183_1 * -2.0) * v159)) + (float)(*(float *)&v16 * v168);
          v176 = (float)(v165 + (float)((float)(v1190_1 * -2.0) * v159)) + (float)(v1099.n64_f32[0] * v168);
          v177 = (float)(v169 + (float)((float)(v1183_1 + v1183_1) * v159)) + (float)(*(float *)&v16 * v170);
          v1073 = (float)((float)(*(float *)&v1097_1
                                * (float)((float)(*(float *)&v16 * (float)(v1190_1 * -2.0))
                                        - (float)(v1099.n64_f32[0] * (float)(v1183_1 + v1183_1))))
                        + (float)((float)(v1182_1 * -2.0) * v159))
                + (float)(*(float *)&v11 * v170);
          v178 = v166 + (float)((float)(v1190_1 + v1190_1) * v159);
          v179 = (float)-v1190_1 - v1190_1;
          v180 = v167 + (float)(*(float *)&v11 * (float)(v1182_1 * -2.0));
          v1103 = (float)(v172 + (float)((float)(v1183_1 + v1183_1) * v159)) + (float)(*(float *)&v16 * v171);
          v181 = v172 + (float)((float)(v1183_1 * -2.0) * v159);
          v182 = (float)((float)(*(float *)&v1097_1
                               * (float)((float)(*(float *)&v16 * (float)(v1190_1 + v1190_1))
                                       - (float)(v1099.n64_f32[0] * (float)(v1183_1 + v1183_1))))
                       + (float)((float)(v1182_1 * -2.0) * v159))
               + (float)(*(float *)&v11 * v171);
          v183 = v179;
          v1080 = v178 + (float)(v1099.n64_f32[0] * v171);
          v184 = v181 + (float)(*(float *)&v16 * v180);
          v1085_1 = (float)(v165 + (float)((float)(v1190_1 + v1190_1) * v159)) + (float)(v1099.n64_f32[0] * v180);
          v186 = (float)(*(float *)&v1097_1
                       * (float)((float)(*(float *)&v16 * (float)(v1190_1 + v1190_1))
                               - (float)(v1099.n64_f32[0] * (float)(v1183_1 * -2.0))))
               + (float)((float)(v1182_1 * -2.0) * v159);
          v187 = *(float *)&v1096_1
               + (float)((float)((float)(*(float *)&v1097_1
                                       * (float)((float)(*(float *)&v16 * (float)(v1190_1 * -2.0))
                                               - (float)(v1099.n64_f32[0] * (float)(v1183_1 * -2.0))))
                               + (float)((float)(v1182_1 * -2.0) * v159))
                       + (float)(*(float *)&v11 * v168));
          *(float *)&v1171 = v1095.n64_f32[0] + v175;
          *((float *)&v1171 + 1) = v1098.n64_f32[0] + v176;
          v1085 = v1085_1;
          v188 = (float)(*(float *)&v1097_1
                       * (float)((float)(v1099.n64_f32[0] * (float)(v1182 + v1182)) - (float)(*(float *)&v11 * v179)))
               + (float)((float)((float)-v1183_1 - v1183_1) * v159);
          v189 = v1098.n64_f32[0] + v173;
          v190 = (float)((float)(v1099.n64_f32[0] * v179) + (float)(*(float *)&v16 * (float)((float)-v1183_1 - v1183_1)))
               + (float)(*(float *)&v11 * (float)(v1182 + v1182));
          v191 = (float)(*(float *)&v1097_1
                       * (float)((float)(*(float *)&v16 * v179)
                               - (float)(v1099.n64_f32[0] * (float)((float)-v1183_1 - v1183_1))))
               + (float)((float)(v1182 + v1182) * v159);
          *(float *)&v1172 = v187;
          *((float *)&v1172 + 1) = v1095.n64_f32[0] + v177;
          v192 = (float)((float)(v1099.n64_f32[0] * v179) + (float)(*(float *)&v16 * (float)(v1183 + v1183)))
               + (float)(*(float *)&v11 * (float)(v1185 + v1185));
          v193 = v1190_1 + v1190_1;
          v194 = v186 + (float)(*(float *)&v11 * v180);
          v1074_1 = (float)((float)(*(float *)&v1097_1
                                  * (float)((float)(*(float *)&v11 * (float)(v174 + v174))
                                          - (float)(*(float *)&v16 * (float)(v1182 + v1182))))
                          + (float)(v179 * v159))
                  + (float)(v1099.n64_f32[0] * v190);
          v196 = (float)(*(float *)&v1097_1
                       * (float)((float)(v1099.n64_f32[0] * (float)(v1185 + v1185)) - (float)(*(float *)&v11 * v179)))
               + (float)((float)(v1183 + v1183) * v159);
          v197 = *(float *)&v1097_1
               * (float)((float)(*(float *)&v16 * v179) - (float)(v1099.n64_f32[0] * (float)(v1183 + v1183)));
          v198 = (float)(*(float *)&v1097_1
                       * (float)((float)(*(float *)&v11 * (float)(v1183 + v1183))
                               - (float)(*(float *)&v16 * (float)(v1185 + v1185))))
               + (float)(v183 * v159);
          v199 = v191 + (float)(*(float *)&v11 * v190);
          *(float *)&v1173 = v189;
          *((float *)&v1173 + 1) = *(float *)&v1096_1 + v1073;
          v200 = v196 + (float)(*(float *)&v16 * v192);
          v1074 = v1074_1;
          v201 = v198 + (float)(v1099.n64_f32[0] * v192);
          v1176 = *(float *)&v1096_1 + v182;
          v1177 = v1095.n64_f32[0] + v184;
          v202 = (float)(v197 + (float)((float)(v1185 + v1185) * v159)) + (float)(*(float *)&v11 * v192);
          v1174 = v1095.n64_f32[0] + v1103;
          v1175 = v1098.n64_f32[0] + v1080;
          v1180_1 = v1095.n64_f32[0] + (float)(v188 + (float)(v1100.n64_f32[0] * v190));
          v204 = (float)((float)(v1099.n64_f32[0] * v193) + (float)(v1100.n64_f32[0] * (float)(v1186 + v1186)))
               + (float)(*(float *)&v11 * (float)(v1188 + v1188));
          v205 = (float)(*(float *)&v1097_1
                       * (float)((float)(*(float *)&v11 * (float)(v1186 + v1186))
                               - (float)(v1100.n64_f32[0] * (float)(v1188 + v1188))))
               + (float)(v193 * v159);
          v206 = (float)(*(float *)&v1097_1
                       * (float)((float)(v1100.n64_f32[0] * v193) - (float)(v1099.n64_f32[0] * (float)(v1186 + v1186))))
               + (float)((float)(v1188 + v1188) * v159);
          v207 = (float)(*(float *)&v1097_1
                       * (float)((float)(*(float *)&v11 * (float)(v1189 + v1189))
                               - (float)(v1100.n64_f32[0] * (float)(v1191 + v1191))))
               + (float)((float)(v1190 + v1190) * v159);
          v208 = (float)(*(float *)&v1097_1
                       * (float)((float)(v1100.n64_f32[0] * (float)(v1190 + v1190))
                               - (float)(v1099.n64_f32[0] * (float)(v1189 + v1189))))
               + (float)((float)(v1191 + v1191) * v159);
          v209 = (float)((float)(v1099.n64_f32[0] * (float)(v1190 + v1190))
                       + (float)(v1100.n64_f32[0] * (float)(v1189 + v1189)))
               + (float)(*(float *)&v11 * (float)(v1191 + v1191));
          v1178 = v1098.n64_f32[0] + v1085;
          v1179 = *(float *)&v1096_1 + v194;
          v1182 = *(float *)&v1096_1 + v199;
          v1183 = v1095.n64_f32[0] + v200;
          v1180 = v1180_1;
          v1181 = v1098.n64_f32[0] + v1074;
          v1184 = v1098.n64_f32[0] + v201;
          v1185 = *(float *)&v1096_1 + v202;
          v1186 = v1095.n64_f32[0]
                + (float)((float)((float)(*(float *)&v1097_1
                                        * (float)((float)(v1099.n64_f32[0] * (float)(v1188 + v1188))
                                                - (float)(*(float *)&v11 * v193)))
                                + (float)((float)(v1186 + v1186) * v159))
                        + (float)(v1100.n64_f32[0] * v204));
          v1187 = v1098.n64_f32[0] + (float)(v205 + (float)(v1099.n64_f32[0] * v204));
          v1188 = *(float *)&v1096_1 + (float)(v206 + (float)(*(float *)&v11 * v204));
          v1189 = v1095.n64_f32[0]
                + (float)((float)((float)(*(float *)&v1097_1
                                        * (float)((float)(v1099.n64_f32[0] * (float)(v1191 + v1191))
                                                - (float)(*(float *)&v11 * (float)(v1190 + v1190))))
                                + (float)((float)(v1189 + v1189) * v159))
                        + (float)(v1100.n64_f32[0] * v209));
          v1190 = v1098.n64_f32[0] + (float)(v207 + (float)(v1099.n64_f32[0] * v209));
          v1191 = *(float *)&v1096_1 + (float)(v208 + (float)(*(float *)&v11 * v209));
          v1170 = ::v1170;
          v1168 = ::v1168;
          v1169 = ::v1169;
          v1164 = ::v1164;
          v1165 = ::v1165;
          v1166 = ::v1166;
          v1167 = ::v1167;
          v1162 = ::v1162;
          v1163 = ::v1163;
          memset(v1150, 0, sizeof(v1150));
          v1151 = 0u;
          memset(&v1152[2], 0, 34);
          *(_OWORD *)&v1152[40] = 0u;
          memset(v1153, 0, sizeof(v1153));
          sub_4E4A28(v1150);
          sub_4E4F2C((char *)&v1150[1] + 8);
          v1152[0] = *((_BYTE *)v1102 + 468);
          *(_OWORD *)&v1152[4] = *((_OWORD *)v1102 + 5);
          v210 = *((_OWORD *)v1102 + 6);
          *(_OWORD *)&v1152[40] = v1127;
          *(_DWORD *)&v1153[24] = 3;
          *(_OWORD *)&v1152[20] = v210;
          v1155 = v1099.n64_u32[0];
          v1158 = v1095.n64_u32[0];
          v1156 = v1101.n64_u32[0];
          v1159 = v1098.n64_u32[0];
          v1154 = v1100.n64_u32[0];
          v1157 = v1097;
          v1160 = LODWORD(v1096);
          v1161_1 = sub_48BC0C(v1150);
          v212 = *((_QWORD *)&v1145 + 1);
          v1161 = v1161_1;
          if ( *((_QWORD *)&v1145 + 1) < v1146 )
            goto LABEL_956;
          goto LABEL_756;
        }
        v441 = 12.0;
        v1163_1 = 0LL;
        v444 = *((float *)v1102_1 + 39);
        v1108_1 = *((float *)v1102_1 + 40);
        v1089_1 = 0;
        v1161 = 0LL;
        v446 = -v1108_1;
        memset(v1150, 0, sizeof(v1150));
        v1151 = 0u;
        v1152[0] = 0;
        memset(&v1152[2], 0, 34);
        *(_OWORD *)&v1152[40] = 0u;
        memset(v1153, 0, sizeof(v1153));
        v1108 = v1108_1;
        v1162 = 0uLL;
        *(_QWORD *)&v1163 = 0LL;
LABEL_359:
        v1089 = v1089_1;
        v447 = (double)v1089_1 * 1.57079633 / 6.0;
        sub_C89DC0(&v1122, &v1121, v447);
        n13 = 0;
        v449 = v446 + (float)((float)-v444 * v1121);
        v450 = v444 * v1122;
        while ( 1 )
        {
          while ( 1 )
          {
            v451 = (double)n13 * 6.28318531 / v441;
            v1142_1 = sub_C89DC0(&v1120, &v1119, v451);
            *(float *)&v452 = v1120;
            v453 = v450 * v1119;
            v454 = v450 * v1120;
            if ( (unsigned __int64)v1163_1 >= (unsigned __int64)v1163 )
              break;
            *v1163_1 = v453;
            v1163_1[1] = v449;
            v1163_1[2] = v454;
            v1163_1 += 3;
            v441 = 12.0;
            ++n13;
            *((_QWORD *)&v1162 + 1) = v1163_1;
            if ( n13 == 13 )
              goto LABEL_358;
          }
          v1162_1 = v1162;
          v455 = (char *)v1163_1 - v1162;
          v456 = 0xAAAAAAAAAAAAAAABLL * ((__int64)((__int64)v1163_1 - v1162) >> 2);
          v457 = v456 + 1;
          if ( v456 + 1 > 0x1555555555555555LL )
            goto LABEL_1002;
          v458 = v1163 - v1162;
          if ( 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2) > v457 )
            v457 = 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2);
          if ( 0xAAAAAAAAAAAAAAABLL * ((__int64)(v1163 - v1162) >> 2) >= 0xAAAAAAAAAAAAAAALL )
            v459 = 0x1555555555555555LL;
          else
            v459 = v457;
          if ( v459 )
          {
            if ( v459 > 0x1555555555555555LL )
              goto LABEL_1024;
            v460 = sub_C83A84(12 * v459);
            v461 = (char *)v1163_1 - v1162_1;
            v462 = (float *)(v460 + 12 * v456);
            *v462 = v453;
            v462[1] = v449;
            v462[2] = v454;
            if ( v1163_1 == (float *)v1162_1 )
            {
LABEL_376:
              v465 = v462;
              v441 = 12.0;
              goto LABEL_377;
            }
          }
          else
          {
            v460 = 0LL;
            v461 = (char *)v1163_1 - v1162;
            v462 = (float *)(4 * ((__int64)((__int64)v1163_1 - v1162) >> 2));
            *v462 = v453;
            v462[1] = v449;
            v462[2] = v454;
            if ( v1163_1 == (float *)v1162_1 )
              goto LABEL_376;
          }
          v441 = 12.0;
          n0x264 = (unsigned __int64)(v461 - 12);
          if ( n0x264 < 0x264 )
            goto LABEL_372;
          v467 = v1163_1 - 3;
          v468 = &v455[v460];
          v469 = ((unsigned __int64)v1163_1 - v1162_1 - 12) / 0xC;
          v470 = 12 * v469;
          v471 = !is_mul_ok(v469, 0xCuLL);
          if ( &v455[v460 - 12 + -12 * v469] > &v455[v460 - 12] )
            goto LABEL_372;
          if ( v471 )
            goto LABEL_372;
          if ( &v467[v470 / 0xFFFFFFFFFFFFFFFCLL] > v467 )
            goto LABEL_372;
          if ( v471 )
            goto LABEL_372;
          if ( &v468[-v470 - 8] > v468 - 8 )
            goto LABEL_372;
          if ( v471 )
            goto LABEL_372;
          v472 = (unsigned __int64)(v1163_1 - 2);
          if ( &v1163_1[v470 / 0xFFFFFFFFFFFFFFFCLL - 2] > v1163_1 - 2 )
            goto LABEL_372;
          if ( v471 )
            goto LABEL_372;
          if ( &v468[-v470 - 4] > v468 - 4 )
            goto LABEL_372;
          if ( v471 )
            goto LABEL_372;
          v473 = (unsigned __int64)(v1163_1 - 1);
          if ( &v1163_1[v470 / 0xFFFFFFFFFFFFFFFCLL - 1] > v1163_1 - 1 || v471 )
            goto LABEL_372;
          v474 = -12LL * v469;
          v475 = &v455[-12 * v469];
          v1163_2 = (unsigned __int64)&v475[v460 - 4];
          v257 = (unsigned __int64)&v475[v460 - 8] >= v473;
          v477 = &v475[v460];
          v478 = v473 + v474;
          v479 = v257 || v472 + v474 >= (unsigned __int64)&v455[v460 - 4];
          v480 = (unsigned __int64)&v467[(unsigned __int64)v474 / 4];
          v481 = !v479;
          v482 = v1163_2 >= (unsigned __int64)v1163_1 || v478 >= (unsigned __int64)v462;
          v483 = !v482;
          v484 = v480 >= (unsigned __int64)&v455[v460 - 8] || (unsigned __int64)(v477 - 12) >= v472;
          if ( !v484 || v481 || v483 )
          {
LABEL_372:
            v1163_3 = v1163_1;
            v465 = v462;
          }
          else
          {
            v485 = (int32x4_t *)(v1163_1 - 12);
            v486 = v462 - 12;
            v487 = n0x264 / 0xC + 1;
            v488 = v487 & 0x3FFFFFFFFFFFFFFCLL;
            v1163_3 = &v1163_1[-3 * (v487 & 0x3FFFFFFFFFFFFFFCLL)];
            v465 = &v462[-3 * (v487 & 0x3FFFFFFFFFFFFFFCLL)];
            do
            {
              v490 = *v485;
              v489 = v485[1];
              v488 -= 4LL;
              v491 = v485[2];
              v485 -= 3;
              v1195.val[2].n128_u64[0] = __PAIR64__(v489.n128_u32[1], v490.n128_u32[2]);
              v1195.val[2].n128_u64[1] = __PAIR64__(v491.n128_u32[3], v491.n128_u32[0]);
              v1195.val[0].n128_u64[0] = __PAIR64__(v490.n128_u32[3], v490.n128_u32[0]);
              v1195.val[0].n128_u64[1] = __PAIR64__(v491.n128_u32[1], v489.n128_u32[2]);
              v1195.val[1] = vrev64q_s32(v489);
              v1195.val[1].n128_u32[0] = v490.n128_u32[1];
              v1195.val[1].n128_u32[3] = v491.n128_u32[2];
              vst3q_f32(v486, v1195);
              v486 -= 12;
            }
            while ( v488 );
            if ( v487 == (v487 & 0x3FFFFFFFFFFFFFFCLL) )
              goto LABEL_377;
          }
          do
          {
            v466 = *(_QWORD *)(v1163_3 - 3);
            v1163_3 -= 3;
            *(_QWORD *)(v465 - 3) = v466;
            v465 -= 3;
            v465[2] = v1163_3[2];
          }
          while ( v1163_3 != (float *)v1162_1 );
LABEL_377:
          v1163_1 = v462 + 3;
          *(_QWORD *)&v1162 = v465;
          *((_QWORD *)&v1162 + 1) = v462 + 3;
          *(_QWORD *)&v1163 = v460 + 12 * v459;
          if ( v1162_1 )
            sub_C83B3C(v1162_1, v458);
          ++n13;
          *((_QWORD *)&v1162 + 1) = v1163_1;
          if ( n13 == 13 )
          {
LABEL_358:
            v1089_1 = v1089 + 1;
            if ( v1089 != 6 )
              goto LABEL_359;
            v589 = 0;
            v1084 = -1431655765 * ((unsigned __int64)((unsigned __int64)v1163_1 - v1162) >> 2);
LABEL_489:
            n13_1 = 0;
            v591 = (float)((float)((float)(v1108 + v1108) * (float)v589) / 3.0) - v1108;
            while ( 2 )
            {
              v592 = (double)n13_1 * 6.28318531 / v441;
              v1142_1 = sub_C89DC0(&v1118, &v1117, v592);
              *(float *)&v593 = v1118;
              v594 = v444 * v1117;
              v595 = v444 * v1118;
              if ( (unsigned __int64)v1163_1 < (unsigned __int64)v1163 )
              {
                *v1163_1 = v594;
                v1163_1[1] = v591;
                v1163_1[2] = v595;
                v1163_1 += 3;
                goto LABEL_491;
              }
              v1162_1 = v1162;
              v596 = (char *)v1163_1 - v1162;
              v597 = 0xAAAAAAAAAAAAAAABLL * ((__int64)((__int64)v1163_1 - v1162) >> 2);
              v598 = v597 + 1;
              if ( v597 + 1 > 0x1555555555555555LL )
                goto LABEL_1004;
              v599 = v1163 - v1162;
              if ( 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2) > v598 )
                v598 = 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2);
              if ( 0xAAAAAAAAAAAAAAABLL * ((__int64)(v1163 - v1162) >> 2) >= 0xAAAAAAAAAAAAAAALL )
                v600 = 0x1555555555555555LL;
              else
                v600 = v598;
              if ( v600 )
              {
                if ( v600 > 0x1555555555555555LL )
                  goto LABEL_1028;
                v601 = sub_C83A84(12 * v600);
                v602 = (char *)v1163_1 - v1162_1;
                v603 = (float *)(v601 + 12 * v597);
                *v603 = v594;
                v603[1] = v591;
                v603[2] = v595;
                if ( v1163_1 != (float *)v1162_1 )
                {
LABEL_502:
                  n0x84 = (unsigned __int64)(v602 - 12);
                  if ( n0x84 < 0x84 )
                    goto LABEL_503;
                  v608 = &v596[-12 * (((unsigned __int64)v1163_1 - v1162_1 - 12) / 0xC)];
                  v1163_4 = (unsigned __int64)&v608[v601 - 4];
                  v610 = &v608[v601 - 8] >= (char *)v1163_1 - 4
                      || &v1163_1[-3 * (((unsigned __int64)v1163_1 - v1162_1 - 12) / 0xC) - 2] >= (float *)&v596[v601 - 4];
                  v611 = (unsigned __int64)&v608[v601 - 12];
                  v612 = !v610;
                  v613 = v1163_4 >= (unsigned __int64)v1163_1
                      || &v1163_1[-3 * (((unsigned __int64)v1163_1 - v1162_1 - 12) / 0xC) - 1] >= v603;
                  v614 = !v613;
                  v615 = &v1163_1[-3 * (((unsigned __int64)v1163_1 - v1162_1 - 12) / 0xC) - 3] >= (float *)&v596[v601 - 8]
                      || v611 >= (unsigned __int64)(v1163_1 - 2);
                  if ( !v615 || v612 || v614 )
                  {
LABEL_503:
                    v1163_5 = v1163_1;
                    v606 = v603;
                  }
                  else
                  {
                    v616 = (int32x4_t *)(v1163_1 - 12);
                    v617 = v603 - 12;
                    v618 = n0x84 / 0xC + 1;
                    v619 = v618 & 0x3FFFFFFFFFFFFFFCLL;
                    v1163_5 = &v1163_1[-3 * (v618 & 0x3FFFFFFFFFFFFFFCLL)];
                    v606 = &v603[-3 * (v618 & 0x3FFFFFFFFFFFFFFCLL)];
                    do
                    {
                      v621 = *v616;
                      v620 = v616[1];
                      v619 -= 4LL;
                      v622 = v616[2];
                      v616 -= 3;
                      v1196.val[2].n128_u64[0] = __PAIR64__(v620.n128_u32[1], v621.n128_u32[2]);
                      v1196.val[2].n128_u64[1] = __PAIR64__(v622.n128_u32[3], v622.n128_u32[0]);
                      v1196.val[0].n128_u64[0] = __PAIR64__(v621.n128_u32[3], v621.n128_u32[0]);
                      v1196.val[0].n128_u64[1] = __PAIR64__(v622.n128_u32[1], v620.n128_u32[2]);
                      v1196.val[1] = vrev64q_s32(v620);
                      v1196.val[1].n128_u32[0] = v621.n128_u32[1];
                      v1196.val[1].n128_u32[3] = v622.n128_u32[2];
                      vst3q_f32(v617, v1196);
                      v617 -= 12;
                    }
                    while ( v619 );
                    if ( v618 == (v618 & 0x3FFFFFFFFFFFFFFCLL) )
                      goto LABEL_508;
                  }
                  do
                  {
                    v607 = *(_QWORD *)(v1163_5 - 3);
                    v1163_5 -= 3;
                    *(_QWORD *)(v606 - 3) = v607;
                    v606 -= 3;
                    v606[2] = v1163_5[2];
                  }
                  while ( v1163_5 != (float *)v1162_1 );
LABEL_508:
                  v1163_1 = v603 + 3;
                  *(_QWORD *)&v1162 = v606;
                  *((_QWORD *)&v1162 + 1) = v603 + 3;
                  *(_QWORD *)&v1163 = v601 + 12 * v600;
                  if ( v1162_1 )
                    sub_C83B3C(v1162_1, v599);
LABEL_491:
                  ++n13_1;
                  *((_QWORD *)&v1162 + 1) = v1163_1;
                  if ( n13_1 != 13 )
                    continue;
                  if ( ++v589 != 4 )
                    goto LABEL_489;
                  v1078 = -1431655765 * ((unsigned __int64)((unsigned __int64)v1163_1 - v1162) >> 2);
                  v1091_1 = 0;
                  while ( 2 )
                  {
                    v1091 = v1091_1;
                    v624 = (double)v1091_1 * 1.57079633 / 6.0;
                    sub_C89DC0(&v1116, &v1115, v624);
                    n13_2 = 0;
                    v626 = v444 * v1116;
                    v627 = v1108 + (float)(v444 * v1115);
LABEL_537:
                    while ( 1 )
                    {
                      v628 = (double)n13_2 * 6.28318531 / v441;
                      v1142_1 = sub_C89DC0(&v1114, &v1113, v628);
                      *(float *)&v629 = v1114;
                      v630 = v626 * v1113;
                      v631 = v626 * v1114;
                      if ( (unsigned __int64)v1163_1 >= (unsigned __int64)v1163 )
                        break;
                      *v1163_1 = v630;
                      v1163_1[1] = v627;
                      v1163_1[2] = v631;
                      v1163_1 += 3;
                      ++n13_2;
                      *((_QWORD *)&v1162 + 1) = v1163_1;
                      if ( n13_2 == 13 )
                        goto LABEL_534;
                    }
                    v1162_1 = v1162;
                    v632 = (char *)v1163_1 - v1162;
                    v633 = 0xAAAAAAAAAAAAAAABLL * ((__int64)((__int64)v1163_1 - v1162) >> 2);
                    v634 = v633 + 1;
                    if ( v633 + 1 > 0x1555555555555555LL )
                      goto LABEL_1006;
                    v635 = v1163 - v1162;
                    if ( 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2) > v634 )
                      v634 = 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2);
                    if ( 0xAAAAAAAAAAAAAAABLL * ((__int64)(v1163 - v1162) >> 2) >= 0xAAAAAAAAAAAAAAALL )
                      v636 = 0x1555555555555555LL;
                    else
                      v636 = v634;
                    if ( v636 )
                    {
                      if ( v636 > 0x1555555555555555LL )
                        goto LABEL_1030;
                      v1142_1 = sub_C83A84(12 * v636);
                      v637 = (char *)v1163_1 - v1162_1;
                      v638 = (float *)(v1142_1 + 12 * v633);
                      *v638 = v630;
                      v638[1] = v627;
                      v638[2] = v631;
                      if ( v1163_1 != (float *)v1162_1 )
                      {
LABEL_547:
                        n0x264_1 = (unsigned __int64)(v637 - 12);
                        if ( n0x264_1 < 0x264 )
                          goto LABEL_548;
                        v643 = v1163_1 - 3;
                        v644 = &v632[v1142_1];
                        v645 = ((unsigned __int64)v1163_1 - v1162_1 - 12) / 0xC;
                        v646 = 12 * v645;
                        v647 = !is_mul_ok(v645, 0xCuLL);
                        if ( &v632[v1142_1 - 12 + -12 * v645] > &v632[v1142_1 - 12] )
                          goto LABEL_548;
                        if ( v647 )
                          goto LABEL_548;
                        if ( &v643[v646 / 0xFFFFFFFFFFFFFFFCLL] > v643 )
                          goto LABEL_548;
                        if ( v647 )
                          goto LABEL_548;
                        if ( &v644[-v646 - 8] > v644 - 8 )
                          goto LABEL_548;
                        if ( v647 )
                          goto LABEL_548;
                        v648 = (unsigned __int64)(v1163_1 - 2);
                        if ( &v1163_1[v646 / 0xFFFFFFFFFFFFFFFCLL - 2] > v1163_1 - 2 )
                          goto LABEL_548;
                        if ( v647 )
                          goto LABEL_548;
                        if ( &v644[-v646 - 4] > v644 - 4 )
                          goto LABEL_548;
                        if ( v647 )
                          goto LABEL_548;
                        v649 = (unsigned __int64)(v1163_1 - 1);
                        if ( &v1163_1[v646 / 0xFFFFFFFFFFFFFFFCLL - 1] > v1163_1 - 1 || v647 )
                          goto LABEL_548;
                        v650 = -12LL * v645;
                        v651 = &v632[-12 * v645];
                        v1163_6 = (unsigned __int64)&v651[v1142_1 - 4];
                        v257 = (unsigned __int64)&v651[v1142_1 - 8] >= v649;
                        v653 = &v651[v1142_1];
                        v654 = v649 + v650;
                        v655 = v257 || v648 + v650 >= (unsigned __int64)&v632[v1142_1 - 4];
                        v656 = (unsigned __int64)&v643[(unsigned __int64)v650 / 4];
                        v657 = !v655;
                        v658 = v1163_6 >= (unsigned __int64)v1163_1 || v654 >= (unsigned __int64)v638;
                        v659 = !v658;
                        v660 = v656 >= (unsigned __int64)&v632[v1142_1 - 8] || (unsigned __int64)(v653 - 12) >= v648;
                        if ( !v660 || v657 || v659 )
                        {
LABEL_548:
                          v1163_7 = v1163_1;
                          v641 = v638;
                        }
                        else
                        {
                          v661 = (long double *)(v1163_1 - 12);
                          v662 = v638 - 12;
                          v663 = n0x264_1 / 0xC + 1;
                          v664 = v663 & 0x3FFFFFFFFFFFFFFCLL;
                          v1163_7 = &v1163_1[-3 * (v663 & 0x3FFFFFFFFFFFFFFCLL)];
                          v641 = &v638[-3 * (v663 & 0x3FFFFFFFFFFFFFFCLL)];
                          do
                          {
                            v665 = *v661;
                            v629 = v661[1];
                            v664 -= 4LL;
                            v666 = *((_OWORD *)v661 + 2);
                            v661 -= 3;
                            v1197.val[2].n128_u64[0] = __PAIR64__(DWORD1(v629), DWORD2(v665));
                            v1197.val[2].n128_u64[1] = __PAIR64__(HIDWORD(v666), v666);
                            v1197.val[0].n128_u64[0] = __PAIR64__(HIDWORD(v665), LODWORD(v665));
                            v1197.val[0].n128_u64[1] = __PAIR64__(DWORD1(v666), DWORD2(v629));
                            v1197.val[1] = vrev64q_s32(*(int32x4_t *)&v629);
                            v1197.val[1].n128_u32[0] = DWORD1(v665);
                            v1197.val[1].n128_u32[3] = DWORD2(v666);
                            vst3q_f32(v662, v1197);
                            v662 -= 12;
                          }
                          while ( v664 );
                          if ( v663 == (v663 & 0x3FFFFFFFFFFFFFFCLL) )
                          {
LABEL_553:
                            v1163_1 = v638 + 3;
                            *(_QWORD *)&v1162 = v641;
                            *((_QWORD *)&v1162 + 1) = v638 + 3;
                            *(_QWORD *)&v1163 = v1142_1 + 12 * v636;
                            if ( v1162_1 )
                              v1142_1 = sub_C83B3C(v1162_1, v635);
                            ++n13_2;
                            *((_QWORD *)&v1162 + 1) = v1163_1;
                            if ( n13_2 == 13 )
                            {
LABEL_534:
                              v1091_1 = v1091 + 1;
                              if ( v1091 != 6 )
                                continue;
                              v1092_1 = 0;
                              v1171 = 0LL;
                              v1172 = 0LL;
                              v1173 = 0LL;
LABEL_603:
                              v700 = 0;
                              v1092 = v1092_1;
                              v1110 = 13 * v1092_1;
                              while ( 2 )
                              {
                                v1172_1 = (char *)v1172;
                                v702 = v700 + v1110;
                                v703 = v700 + v1110 + 13;
                                v704 = v700 + v1110 + 1;
                                if ( (__int64)(v1173 - (_QWORD)v1172) >= 9 )
                                {
                                  *v1172 = v702;
                                  *((_DWORD *)v1172_1 + 1) = v703;
                                  *((_DWORD *)v1172_1 + 2) = v704;
                                  v1172_2 = (int *)(v1172_1 + 12);
                                  v1172 = v1172_2;
                                  goto LABEL_628;
                                }
                                v1171_3 = v1171;
                                v706 = (char *)((char *)v1172 - v1171);
                                v1162_1 = ((char *)v1172 - v1171) >> 2;
                                if ( (unsigned __int64)(v1162_1 + 3) >> 62 )
                                  goto LABEL_1012;
                                v707 = v1173 - (_QWORD)v1171;
                                v708 = (__int64)(v1173 - (_QWORD)v1171) >> 1;
                                if ( v708 <= v1162_1 + 3 )
                                  v708 = v1162_1 + 3;
                                if ( v707 >= 0x7FFFFFFFFFFFFFFCLL )
                                  v709 = 0x3FFFFFFFFFFFFFFFLL;
                                else
                                  v709 = v708;
                                if ( v709 )
                                {
                                  if ( v709 >> 62 )
                                    goto LABEL_1036;
                                  v1142_1 = sub_C83A84(4 * v709);
                                  v1162_2 = (int *)(v1142_1 + 4 * v1162_1);
                                  *v1162_2 = v702;
                                  v1162_2[1] = v703;
                                  v1162_2[2] = v704;
                                  if ( v1171_3 != v1172_1 )
                                  {
LABEL_616:
                                    if ( (unsigned __int64)(v706 - 4) < 0x1C )
                                    {
                                      v1162_1 = (__int64)v1162_2;
                                      goto LABEL_625;
                                    }
                                    v1162_1 = (__int64)v1162_2;
                                    if ( (unsigned __int64)&v1171_3[-v1142_1] < 0x20 )
                                      goto LABEL_1101;
                                    v712 = ((unsigned __int64)(v706 - 4) >> 2) + 1;
                                    v713 = 4 * (v712 & 0x7FFFFFFFFFFFFFF8LL);
                                    v714 = v712 & 0x7FFFFFFFFFFFFFF8LL;
                                    v1172_1 -= v713;
                                    v1162_1 = (__int64)&v1162_2[v713 / 0xFFFFFFFFFFFFFFFCLL];
                                    v715 = (long double *)&v706[(_QWORD)v1171_3 - 16];
                                    v716 = v1162_2 - 4;
                                    do
                                    {
                                      v717 = *((_OWORD *)v715 - 1);
                                      v629 = *v715;
                                      v714 -= 8LL;
                                      v715 -= 2;
                                      *((_OWORD *)v716 - 1) = v717;
                                      *(long double *)v716 = v629;
                                      v716 -= 8;
                                    }
                                    while ( v714 );
                                    if ( v712 != (v712 & 0x7FFFFFFFFFFFFFF8LL) )
                                    {
LABEL_1101:
                                      do
                                      {
LABEL_625:
                                        v718 = *((_DWORD *)v1172_1 - 1);
                                        v1172_1 -= 4;
                                        *(_DWORD *)(v1162_1 - 4) = v718;
                                        v1162_1 -= 4LL;
                                      }
                                      while ( v1172_1 != v1171_3 );
                                    }
LABEL_626:
                                    v1172_2 = v1162_2 + 3;
                                    v1171 = (char *)v1162_1;
                                    v1172 = v1162_2 + 3;
                                    v1173 = v1142_1 + 4 * v709;
                                    if ( v1171_3 )
                                    {
                                      v1142_1 = sub_C83B3C(v1171_3, v707);
                                      v1172_2 = v1172;
LABEL_628:
                                      v1162_1 = (__int64)v1171;
                                    }
                                    v719 = v702 + 14;
                                    if ( (__int64)(v1173 - (_QWORD)v1172_2) >= 9 )
                                    {
                                      *v1172_2 = v704;
                                      v1172_2[1] = v703;
                                      v1172_2[2] = v719;
                                      v1172 = v1172_2 + 3;
                                      goto LABEL_605;
                                    }
                                    v720 = (char *)v1172_2 - v1162_1;
                                    v721 = ((__int64)v1172_2 - v1162_1) >> 2;
                                    if ( (unsigned __int64)(v721 + 3) >> 62 )
                                      goto LABEL_1014;
                                    v722 = v1173 - v1162_1;
                                    v723 = (__int64)(v1173 - v1162_1) >> 1;
                                    if ( v723 <= v721 + 3 )
                                      v723 = v721 + 3;
                                    if ( v722 >= 0x7FFFFFFFFFFFFFFCLL )
                                      v724 = 0x3FFFFFFFFFFFFFFFLL;
                                    else
                                      v724 = v723;
                                    if ( v724 )
                                    {
                                      if ( v724 >> 62 )
                                        goto LABEL_1038;
                                      v1142_1 = sub_C83A84(4 * v724);
                                      v1171_12 = (int *)(v1142_1 + 4 * v721);
                                      *v1171_12 = v704;
                                      v1171_12[1] = v703;
                                      v1171_12[2] = v719;
                                      if ( (int *)v1162_1 != v1172_2 )
                                      {
LABEL_639:
                                        if ( (unsigned __int64)(v720 - 4) < 0x1C )
                                        {
                                          v1171_4 = v1171_12;
                                          goto LABEL_647;
                                        }
                                        v1171_4 = v1171_12;
                                        if ( (unsigned __int64)(v1162_1 - v1142_1) < 0x20 )
                                          goto LABEL_1102;
                                        v727 = v1171_12 - 4;
                                        v728 = (long double *)(v1172_2 - 4);
                                        v729 = ((unsigned __int64)(v720 - 4) >> 2) + 1;
                                        v730 = 4 * (v729 & 0x7FFFFFFFFFFFFFF8LL);
                                        v731 = v729 & 0x7FFFFFFFFFFFFFF8LL;
                                        v1172_2 = (int *)((char *)v1172_2 - v730);
                                        v1171_4 = &v1171_12[v730 / 0xFFFFFFFFFFFFFFFCLL];
                                        do
                                        {
                                          v732 = *((_OWORD *)v728 - 1);
                                          v629 = *v728;
                                          v731 -= 8LL;
                                          v728 -= 2;
                                          *((_OWORD *)v727 - 1) = v732;
                                          *(long double *)v727 = v629;
                                          v727 -= 8;
                                        }
                                        while ( v731 );
                                        if ( v729 != (v729 & 0x7FFFFFFFFFFFFFF8LL) )
                                        {
LABEL_1102:
                                          do
                                          {
LABEL_647:
                                            v733 = *--v1172_2;
                                            *--v1171_4 = v733;
                                          }
                                          while ( v1172_2 != (int *)v1162_1 );
                                        }
LABEL_648:
                                        v1171 = (char *)v1171_4;
                                        v1172 = v1171_12 + 3;
                                        v1173 = v1142_1 + 4 * v724;
                                        if ( v1162_1 )
                                          v1142_1 = sub_C83B3C(v1162_1, v722);
LABEL_605:
                                        if ( ++v700 != 12 )
                                          continue;
                                        v1092_1 = v1092 + 1;
                                        if ( v1092 != 5 )
                                          goto LABEL_603;
                                        v1093_1 = 0;
                                        while ( 2 )
                                        {
                                          v735 = 0;
                                          v1093 = v1093_1;
                                          v1111 = v1084 + 13 * v1093_1;
LABEL_655:
                                          v1172_3 = (char *)v1172;
                                          v737 = v1111 + v735;
                                          v738 = v1111 + v735 + 13;
                                          v739 = v1111 + v735 + 1;
                                          if ( (__int64)(v1173 - (_QWORD)v1172) >= 9 )
                                          {
                                            *v1172 = v737;
                                            *((_DWORD *)v1172_3 + 1) = v738;
                                            *((_DWORD *)v1172_3 + 2) = v739;
                                            v1172_4 = (int *)(v1172_3 + 12);
                                            v1172 = v1172_4;
                                            goto LABEL_677;
                                          }
                                          v1171_5 = v1171;
                                          v741 = (char *)((char *)v1172 - v1171);
                                          v1162_1 = ((char *)v1172 - v1171) >> 2;
                                          if ( (unsigned __int64)(v1162_1 + 3) >> 62 )
                                            goto LABEL_1016;
                                          v742 = v1173 - (_QWORD)v1171;
                                          v743 = (__int64)(v1173 - (_QWORD)v1171) >> 1;
                                          if ( v743 <= v1162_1 + 3 )
                                            v743 = v1162_1 + 3;
                                          if ( v742 >= 0x7FFFFFFFFFFFFFFCLL )
                                            v744 = 0x3FFFFFFFFFFFFFFFLL;
                                          else
                                            v744 = v743;
                                          if ( v744 )
                                          {
                                            if ( v744 >> 62 )
                                              goto LABEL_1040;
                                            v1142_1 = sub_C83A84(4 * v744);
                                            v1162_3 = (int *)(v1142_1 + 4 * v1162_1);
                                            *v1162_3 = v737;
                                            v1162_3[1] = v738;
                                            v1162_3[2] = v739;
                                            if ( v1171_5 != v1172_3 )
                                            {
LABEL_665:
                                              if ( (unsigned __int64)(v741 - 4) < 0x1C )
                                              {
                                                v1162_1 = (__int64)v1162_3;
                                                goto LABEL_674;
                                              }
                                              v1162_1 = (__int64)v1162_3;
                                              if ( (unsigned __int64)&v1171_5[-v1142_1] < 0x20 )
                                                goto LABEL_1103;
                                              v747 = ((unsigned __int64)(v741 - 4) >> 2) + 1;
                                              v748 = 4 * (v747 & 0x7FFFFFFFFFFFFFF8LL);
                                              v749 = v747 & 0x7FFFFFFFFFFFFFF8LL;
                                              v1172_3 -= v748;
                                              v1162_1 = (__int64)&v1162_3[v748 / 0xFFFFFFFFFFFFFFFCLL];
                                              v750 = (long double *)&v741[(_QWORD)v1171_5 - 16];
                                              v751 = v1162_3 - 4;
                                              do
                                              {
                                                v752 = *((_OWORD *)v750 - 1);
                                                v629 = *v750;
                                                v749 -= 8LL;
                                                v750 -= 2;
                                                *((_OWORD *)v751 - 1) = v752;
                                                *(long double *)v751 = v629;
                                                v751 -= 8;
                                              }
                                              while ( v749 );
                                              if ( v747 != (v747 & 0x7FFFFFFFFFFFFFF8LL) )
                                              {
LABEL_1103:
                                                do
                                                {
LABEL_674:
                                                  v753 = *((_DWORD *)v1172_3 - 1);
                                                  v1172_3 -= 4;
                                                  *(_DWORD *)(v1162_1 - 4) = v753;
                                                  v1162_1 -= 4LL;
                                                }
                                                while ( v1172_3 != v1171_5 );
                                              }
LABEL_675:
                                              v1172_4 = v1162_3 + 3;
                                              v1171 = (char *)v1162_1;
                                              v1172 = v1162_3 + 3;
                                              v1173 = v1142_1 + 4 * v744;
                                              if ( v1171_5 )
                                              {
                                                v1142_1 = sub_C83B3C(v1171_5, v742);
                                                v1172_4 = v1172;
LABEL_677:
                                                v1162_1 = (__int64)v1171;
                                              }
                                              v754 = v737 + 14;
                                              if ( (__int64)(v1173 - (_QWORD)v1172_4) < 9 )
                                              {
                                                v755 = (char *)v1172_4 - v1162_1;
                                                v756 = ((__int64)v1172_4 - v1162_1) >> 2;
                                                if ( (unsigned __int64)(v756 + 3) >> 62 )
                                                  goto LABEL_1018;
                                                v757 = v1173 - v1162_1;
                                                v758 = (__int64)(v1173 - v1162_1) >> 1;
                                                if ( v758 <= v756 + 3 )
                                                  v758 = v756 + 3;
                                                if ( v757 >= 0x7FFFFFFFFFFFFFFCLL )
                                                  v759 = 0x3FFFFFFFFFFFFFFFLL;
                                                else
                                                  v759 = v758;
                                                if ( v759 )
                                                {
                                                  if ( v759 >> 62 )
                                                    goto LABEL_1042;
                                                  v1142_1 = sub_C83A84(4 * v759);
                                                  v1171_11 = (int *)(v1142_1 + 4 * v756);
                                                  *v1171_11 = v739;
                                                  v1171_11[1] = v738;
                                                  v1171_11[2] = v754;
                                                  if ( (int *)v1162_1 != v1172_4 )
                                                  {
LABEL_688:
                                                    if ( (unsigned __int64)(v755 - 4) < 0x1C )
                                                    {
                                                      v1171_6 = v1171_11;
                                                      goto LABEL_696;
                                                    }
                                                    v1171_6 = v1171_11;
                                                    if ( (unsigned __int64)(v1162_1 - v1142_1) < 0x20 )
                                                      goto LABEL_1104;
                                                    v762 = v1171_11 - 4;
                                                    v763 = (long double *)(v1172_4 - 4);
                                                    v764 = ((unsigned __int64)(v755 - 4) >> 2) + 1;
                                                    v765 = 4 * (v764 & 0x7FFFFFFFFFFFFFF8LL);
                                                    v766 = v764 & 0x7FFFFFFFFFFFFFF8LL;
                                                    v1172_4 = (int *)((char *)v1172_4 - v765);
                                                    v1171_6 = &v1171_11[v765 / 0xFFFFFFFFFFFFFFFCLL];
                                                    do
                                                    {
                                                      v767 = *((_OWORD *)v763 - 1);
                                                      v629 = *v763;
                                                      v766 -= 8LL;
                                                      v763 -= 2;
                                                      *((_OWORD *)v762 - 1) = v767;
                                                      *(long double *)v762 = v629;
                                                      v762 -= 8;
                                                    }
                                                    while ( v766 );
                                                    if ( v764 != (v764 & 0x7FFFFFFFFFFFFFF8LL) )
                                                    {
LABEL_1104:
                                                      do
                                                      {
LABEL_696:
                                                        v768 = *--v1172_4;
                                                        *--v1171_6 = v768;
                                                      }
                                                      while ( v1172_4 != (int *)v1162_1 );
                                                    }
LABEL_697:
                                                    v1171 = (char *)v1171_6;
                                                    v1172 = v1171_11 + 3;
                                                    v1173 = v1142_1 + 4 * v759;
                                                    if ( v1162_1 )
                                                      v1142_1 = sub_C83B3C(v1162_1, v757);
LABEL_654:
                                                    if ( ++v735 == 12 )
                                                    {
                                                      v1093_1 = v1093 + 1;
                                                      if ( v1093 != 2 )
                                                        continue;
                                                      v1094_1 = 0;
                                                      while ( 2 )
                                                      {
                                                        v770 = 0;
                                                        v1094 = v1094_1;
                                                        v1112 = v1078 + 13 * v1094_1;
LABEL_704:
                                                        v1172_5 = (char *)v1172;
                                                        v772 = v1112 + v770;
                                                        v773 = v1112 + v770 + 13;
                                                        v774 = v1112 + v770 + 1;
                                                        if ( (__int64)(v1173 - (_QWORD)v1172) >= 9 )
                                                        {
                                                          *v1172 = v772;
                                                          *((_DWORD *)v1172_5 + 1) = v773;
                                                          *((_DWORD *)v1172_5 + 2) = v774;
                                                          v1172_6 = (int *)(v1172_5 + 12);
                                                          v1172 = v1172_6;
                                                          goto LABEL_726;
                                                        }
                                                        v1171_7 = v1171;
                                                        v776 = (char *)((char *)v1172 - v1171);
                                                        v1162_1 = ((char *)v1172 - v1171) >> 2;
                                                        if ( (unsigned __int64)(v1162_1 + 3) >> 62 )
                                                          goto LABEL_1020;
                                                        v777 = v1173 - (_QWORD)v1171;
                                                        v778 = (__int64)(v1173 - (_QWORD)v1171) >> 1;
                                                        if ( v778 <= v1162_1 + 3 )
                                                          v778 = v1162_1 + 3;
                                                        if ( v777 >= 0x7FFFFFFFFFFFFFFCLL )
                                                          v779 = 0x3FFFFFFFFFFFFFFFLL;
                                                        else
                                                          v779 = v778;
                                                        if ( v779 )
                                                        {
                                                          if ( v779 >> 62 )
                                                            goto LABEL_1044;
                                                          v1142_1 = sub_C83A84(4 * v779);
                                                          v1162_4 = (int *)(v1142_1 + 4 * v1162_1);
                                                          *v1162_4 = v772;
                                                          v1162_4[1] = v773;
                                                          v1162_4[2] = v774;
                                                          if ( v1171_7 != v1172_5 )
                                                          {
LABEL_714:
                                                            if ( (unsigned __int64)(v776 - 4) < 0x1C )
                                                            {
                                                              v1162_1 = (__int64)v1162_4;
                                                              goto LABEL_723;
                                                            }
                                                            v1162_1 = (__int64)v1162_4;
                                                            if ( (unsigned __int64)&v1171_7[-v1142_1] < 0x20 )
                                                              goto LABEL_1105;
                                                            v782 = ((unsigned __int64)(v776 - 4) >> 2) + 1;
                                                            v783 = 4 * (v782 & 0x7FFFFFFFFFFFFFF8LL);
                                                            v784 = v782 & 0x7FFFFFFFFFFFFFF8LL;
                                                            v1172_5 -= v783;
                                                            v1162_1 = (__int64)&v1162_4[v783 / 0xFFFFFFFFFFFFFFFCLL];
                                                            v785 = (long double *)&v776[(_QWORD)v1171_7 - 16];
                                                            v786 = v1162_4 - 4;
                                                            do
                                                            {
                                                              v787 = *((_OWORD *)v785 - 1);
                                                              v629 = *v785;
                                                              v784 -= 8LL;
                                                              v785 -= 2;
                                                              *((_OWORD *)v786 - 1) = v787;
                                                              *(long double *)v786 = v629;
                                                              v786 -= 8;
                                                            }
                                                            while ( v784 );
                                                            if ( v782 != (v782 & 0x7FFFFFFFFFFFFFF8LL) )
                                                            {
LABEL_1105:
                                                              do
                                                              {
LABEL_723:
                                                                v788 = *((_DWORD *)v1172_5 - 1);
                                                                v1172_5 -= 4;
                                                                *(_DWORD *)(v1162_1 - 4) = v788;
                                                                v1162_1 -= 4LL;
                                                              }
                                                              while ( v1172_5 != v1171_7 );
                                                            }
LABEL_724:
                                                            v1172_6 = v1162_4 + 3;
                                                            v1171 = (char *)v1162_1;
                                                            v1172 = v1162_4 + 3;
                                                            v1173 = v1142_1 + 4 * v779;
                                                            if ( v1171_7 )
                                                            {
                                                              v1142_1 = sub_C83B3C(v1171_7, v777);
                                                              v1172_6 = v1172;
LABEL_726:
                                                              v1162_1 = (__int64)v1171;
                                                            }
                                                            v789 = v772 + 14;
                                                            if ( (__int64)(v1173 - (_QWORD)v1172_6) < 9 )
                                                            {
                                                              v790 = (char *)v1172_6 - v1162_1;
                                                              v791 = ((__int64)v1172_6 - v1162_1) >> 2;
                                                              if ( (unsigned __int64)(v791 + 3) >> 62 )
                                                                goto LABEL_1022;
                                                              v792 = v1173 - v1162_1;
                                                              v793 = (__int64)(v1173 - v1162_1) >> 1;
                                                              if ( v793 <= v791 + 3 )
                                                                v793 = v791 + 3;
                                                              if ( v792 >= 0x7FFFFFFFFFFFFFFCLL )
                                                                v794 = 0x3FFFFFFFFFFFFFFFLL;
                                                              else
                                                                v794 = v793;
                                                              if ( v794 )
                                                              {
                                                                if ( v794 >> 62 )
                                                                  goto LABEL_1046;
                                                                v1142_1 = sub_C83A84(4 * v794);
                                                                v1171_10 = (int *)(v1142_1 + 4 * v791);
                                                                *v1171_10 = v774;
                                                                v1171_10[1] = v773;
                                                                v1171_10[2] = v789;
                                                                if ( (int *)v1162_1 != v1172_6 )
                                                                {
LABEL_737:
                                                                  if ( (unsigned __int64)(v790 - 4) < 0x1C )
                                                                  {
                                                                    v1171_8 = v1171_10;
                                                                    goto LABEL_745;
                                                                  }
                                                                  v1171_8 = v1171_10;
                                                                  if ( (unsigned __int64)(v1162_1 - v1142_1) < 0x20 )
                                                                    goto LABEL_1106;
                                                                  v797 = v1171_10 - 4;
                                                                  v798 = (long double *)(v1172_6 - 4);
                                                                  v799 = ((unsigned __int64)(v790 - 4) >> 2) + 1;
                                                                  v800 = 4 * (v799 & 0x7FFFFFFFFFFFFFF8LL);
                                                                  v801 = v799 & 0x7FFFFFFFFFFFFFF8LL;
                                                                  v1172_6 = (int *)((char *)v1172_6 - v800);
                                                                  v1171_8 = &v1171_10[v800 / 0xFFFFFFFFFFFFFFFCLL];
                                                                  do
                                                                  {
                                                                    v802 = *((_OWORD *)v798 - 1);
                                                                    v629 = *v798;
                                                                    v801 -= 8LL;
                                                                    v798 -= 2;
                                                                    *((_OWORD *)v797 - 1) = v802;
                                                                    *(long double *)v797 = v629;
                                                                    v797 -= 8;
                                                                  }
                                                                  while ( v801 );
                                                                  if ( v799 != (v799 & 0x7FFFFFFFFFFFFFF8LL) )
                                                                  {
LABEL_1106:
                                                                    do
                                                                    {
LABEL_745:
                                                                      v803 = *--v1172_6;
                                                                      *--v1171_8 = v803;
                                                                    }
                                                                    while ( v1172_6 != (int *)v1162_1 );
                                                                  }
LABEL_746:
                                                                  v1171 = (char *)v1171_8;
                                                                  v1172 = v1171_10 + 3;
                                                                  v1173 = v1142_1 + 4 * v794;
                                                                  if ( v1162_1 )
                                                                    v1142_1 = sub_C83B3C(v1162_1, v792);
LABEL_703:
                                                                  if ( ++v770 == 12 )
                                                                  {
                                                                    v1094_1 = v1094 + 1;
                                                                    if ( v1094 == 5 )
                                                                    {
                                                                      v1162_7 = (float *)*((_QWORD *)&v1162 + 1);
                                                                      v806 = v1095.n64_f32[0];
                                                                      v805 = *(float *)&v1096;
                                                                      v807 = v1098.n64_f32[0];
                                                                      v809 = v1100.n64_f32[0];
                                                                      v808 = v1101.n64_f32[0];
                                                                      if ( (_QWORD)v1162 != *((_QWORD *)&v1162 + 1) )
                                                                      {
                                                                        v810 = -v1101.n64_f32[0];
                                                                        v811 = -v1100.n64_f32[0];
                                                                        v812 = -v1099.n64_f32[0];
                                                                        n0x23 = *((_QWORD *)&v1162 + 1) - v1162 - 12;
                                                                        v1162_5 = (float *)v1162;
                                                                        *(float *)&v629 = (float)(*(float *)&v1097
                                                                                                * *(float *)&v1097)
                                                                                        + -0.5;
                                                                        if ( n0x23 <= 0x23 )
                                                                          goto LABEL_1107;
                                                                        v815 = vdupq_lane_s32(v1099, 0);
                                                                        v816 = vdupq_lane_s32(v1100, 0);
                                                                        v817 = vdupq_lane_s32(v1101, 0);
                                                                        v818 = vdupq_lane_s32(*(int32x2_t *)&v629, 0);
                                                                        v819 = vdupq_lane_s32(v1095, 0);
                                                                        v820 = vdupq_lane_s32(v1098, 0);
                                                                        v1162_6 = (float *)v1162;
                                                                        v822 = vdupq_lane_s32(*(int32x2_t *)&v1096, 0);
                                                                        v823 = n0x23 / 0xC + 1;
                                                                        v1162_5 = (float *)(v1162
                                                                                          + 12
                                                                                          * (v823 & 0x3FFFFFFFFFFFFFFCLL));
                                                                        v824 = v823 & 0x3FFFFFFFFFFFFFFCLL;
                                                                        do
                                                                        {
                                                                          v1199 = vld3q_f32(v1162_6);
                                                                          v824 -= 4LL;
                                                                          v825 = vaddq_f32(v1199.val[1], v1199.val[1]);
                                                                          v826 = vaddq_f32(v1199.val[2], v1199.val[2]);
                                                                          v1199.val[0] = vaddq_f32(
                                                                                           v1199.val[0],
                                                                                           v1199.val[0]);
                                                                          v827 = vmlaq_f32(
                                                                                   vmlaq_f32(
                                                                                     vmulq_n_f32(v825, v1099.n64_f32[0]),
                                                                                     v1199.val[0],
                                                                                     v816),
                                                                                   v826,
                                                                                   v817);
                                                                          v1199.val[2] = vmlaq_f32(
                                                                                           vmlaq_f32(
                                                                                             vmulq_n_f32(
                                                                                               vmlaq_f32(
                                                                                                 vmulq_n_f32(v826, v811),
                                                                                                 v1199.val[0],
                                                                                                 v817),
                                                                                               *(float *)&v1097),
                                                                                             v818,
                                                                                             v825),
                                                                                           v827,
                                                                                           v815);
                                                                          v828 = vmlaq_f32(
                                                                                   vmlaq_f32(
                                                                                     vmulq_n_f32(
                                                                                       vmlaq_f32(
                                                                                         vmulq_n_f32(v1199.val[0], v812),
                                                                                         v825,
                                                                                         v816),
                                                                                       *(float *)&v1097),
                                                                                     v818,
                                                                                     v826),
                                                                                   v827,
                                                                                   v817);
                                                                          v1201.val[0] = vaddq_f32(
                                                                                           v819,
                                                                                           vmlaq_f32(
                                                                                             vmlaq_f32(
                                                                                               vmulq_n_f32(
                                                                                                 vmlaq_f32(
                                                                                                   vmulq_n_f32(
                                                                                                     v825,
                                                                                                     v810),
                                                                                                   v826,
                                                                                                   v815),
                                                                                                 *(float *)&v1097),
                                                                                               v818,
                                                                                               v1199.val[0]),
                                                                                             v827,
                                                                                             v816));
                                                                          v1201.val[1] = vaddq_f32(v820, v1199.val[2]);
                                                                          v1201.val[2] = vaddq_f32(v822, v828);
                                                                          vst3q_f32(v1162_6, v1201);
                                                                          v1162_6 += 12;
                                                                        }
                                                                        while ( v824 );
                                                                        v806 = v1095.n64_f32[0];
                                                                        v805 = *(float *)&v1096;
                                                                        v809 = v1100.n64_f32[0];
                                                                        v808 = v1101.n64_f32[0];
                                                                        v807 = v1098.n64_f32[0];
                                                                        if ( v823 != (v823 & 0x3FFFFFFFFFFFFFFCLL) )
                                                                        {
LABEL_1107:
                                                                          do
                                                                          {
                                                                            v829 = *v1162_5 + *v1162_5;
                                                                            v830 = v1162_5[1] + v1162_5[1];
                                                                            v831 = v1162_5[2] + v1162_5[2];
                                                                            v832 = (float)((float)(v1099.n64_f32[0]
                                                                                                 * v830)
                                                                                         + (float)(v809 * v829))
                                                                                 + (float)(v808 * v831);
                                                                            *v1162_5 = v806
                                                                                     + (float)((float)((float)(*(float *)&v1097 * (float)((float)(v830 * v810) + (float)(v1099.n64_f32[0] * v831))) + (float)(v829 * *(float *)&v629))
                                                                                             + (float)(v809 * v832));
                                                                            v1162_5[1] = v807
                                                                                       + (float)((float)((float)(*(float *)&v1097 * (float)((float)(v831 * v811) + (float)(v808 * v829))) + (float)(v830 * *(float *)&v629))
                                                                                               + (float)(v1099.n64_f32[0] * v832));
                                                                            v1162_5[2] = v805
                                                                                       + (float)((float)((float)(*(float *)&v1097 * (float)((float)(v829 * v812) + (float)(v809 * v830))) + (float)(v831 * *(float *)&v629))
                                                                                               + (float)(v808 * v832));
                                                                            v1162_5 += 3;
                                                                          }
                                                                          while ( v1162_5 != v1162_7 );
                                                                        }
                                                                      }
                                                                      sub_4E4A28(v1150);
                                                                      sub_4E4F2C((char *)&v1150[1] + 8);
                                                                      v1152[0] = *((_BYTE *)v1102 + 468);
                                                                      *(_OWORD *)&v1152[4] = *((_OWORD *)v1102 + 5);
                                                                      v833 = *((_OWORD *)v1102 + 6);
                                                                      *(_OWORD *)&v1152[40] = v1127;
                                                                      *(_DWORD *)&v1153[24] = 2;
                                                                      *(_OWORD *)&v1152[20] = v833;
                                                                      v1155 = v1099.n64_u32[0];
                                                                      v1158 = v1095.n64_u32[0];
                                                                      v1156 = v1101.n64_u32[0];
                                                                      v1159 = v1098.n64_u32[0];
                                                                      v1154 = v1100.n64_u32[0];
                                                                      v1157 = v1097;
                                                                      v1160 = LODWORD(v1096);
                                                                      v1161_2 = sub_48BC0C(v1150);
                                                                      v835 = *((_QWORD *)&v1145 + 1);
                                                                      v1161 = v1161_2;
                                                                      if ( *((_QWORD *)&v1145 + 1) < v1146 )
                                                                      {
LABEL_758:
                                                                        sub_47B7CC(*((_QWORD *)&v1145 + 1), v1150);
                                                                        v837 = v835 + 168;
                                                                        goto LABEL_948;
                                                                      }
LABEL_947:
                                                                      v837 = sub_4E5090(&v1145, v1150);
LABEL_948:
                                                                      *((_QWORD *)&v1145 + 1) = v837;
                                                                      if ( v1171 )
                                                                      {
                                                                        v1171_9 = v1171;
                                                                        v1172 = (int *)v1171;
                                                                        v698 = v1173 - (_QWORD)v1171;
LABEL_950:
                                                                        sub_C83B3C(v1171_9, v698);
                                                                      }
                                                                      goto LABEL_951;
                                                                    }
                                                                    continue;
                                                                  }
                                                                  goto LABEL_704;
                                                                }
                                                              }
                                                              else
                                                              {
                                                                v1142_1 = 0LL;
                                                                v1171_10 = (int *)(4 * v791);
                                                                *v1171_10 = v774;
                                                                v1171_10[1] = v773;
                                                                v1171_10[2] = v789;
                                                                if ( (int *)v1162_1 != v1172_6 )
                                                                  goto LABEL_737;
                                                              }
                                                              v1171_8 = v1171_10;
                                                              goto LABEL_746;
                                                            }
                                                            *v1172_6 = v774;
                                                            v1172_6[1] = v773;
                                                            v1172_6[2] = v789;
                                                            v1172 = v1172_6 + 3;
                                                            goto LABEL_703;
                                                          }
                                                        }
                                                        else
                                                        {
                                                          v1142_1 = 0LL;
                                                          v1162_4 = (int *)(4 * v1162_1);
                                                          *v1162_4 = v772;
                                                          v1162_4[1] = v773;
                                                          v1162_4[2] = v774;
                                                          if ( v1171_7 != v1172_5 )
                                                            goto LABEL_714;
                                                        }
                                                        break;
                                                      }
                                                      v1162_1 = (__int64)v1162_4;
                                                      goto LABEL_724;
                                                    }
                                                    goto LABEL_655;
                                                  }
                                                }
                                                else
                                                {
                                                  v1142_1 = 0LL;
                                                  v1171_11 = (int *)(4 * v756);
                                                  *v1171_11 = v739;
                                                  v1171_11[1] = v738;
                                                  v1171_11[2] = v754;
                                                  if ( (int *)v1162_1 != v1172_4 )
                                                    goto LABEL_688;
                                                }
                                                v1171_6 = v1171_11;
                                                goto LABEL_697;
                                              }
                                              *v1172_4 = v739;
                                              v1172_4[1] = v738;
                                              v1172_4[2] = v754;
                                              v1172 = v1172_4 + 3;
                                              goto LABEL_654;
                                            }
                                          }
                                          else
                                          {
                                            v1142_1 = 0LL;
                                            v1162_3 = (int *)(4 * v1162_1);
                                            *v1162_3 = v737;
                                            v1162_3[1] = v738;
                                            v1162_3[2] = v739;
                                            if ( v1171_5 != v1172_3 )
                                              goto LABEL_665;
                                          }
                                          break;
                                        }
                                        v1162_1 = (__int64)v1162_3;
                                        goto LABEL_675;
                                      }
                                    }
                                    else
                                    {
                                      v1142_1 = 0LL;
                                      v1171_12 = (int *)(4 * v721);
                                      *v1171_12 = v704;
                                      v1171_12[1] = v703;
                                      v1171_12[2] = v719;
                                      if ( (int *)v1162_1 != v1172_2 )
                                        goto LABEL_639;
                                    }
                                    v1171_4 = v1171_12;
                                    goto LABEL_648;
                                  }
                                }
                                else
                                {
                                  v1142_1 = 0LL;
                                  v1162_2 = (int *)(4 * v1162_1);
                                  *v1162_2 = v702;
                                  v1162_2[1] = v703;
                                  v1162_2[2] = v704;
                                  if ( v1171_3 != v1172_1 )
                                    goto LABEL_616;
                                }
                                break;
                              }
                              v1162_1 = (__int64)v1162_2;
                              goto LABEL_626;
                            }
                            goto LABEL_537;
                          }
                        }
                        do
                        {
                          v642 = *(_QWORD *)(v1163_7 - 3);
                          v1163_7 -= 3;
                          DWORD1(v629) = HIDWORD(v642);
                          *(_QWORD *)(v641 - 3) = v642;
                          v641 -= 3;
                          *(float *)&v629 = v1163_7[2];
                          v641[2] = *(float *)&v629;
                        }
                        while ( v1163_7 != (float *)v1162_1 );
                        goto LABEL_553;
                      }
                    }
                    else
                    {
                      v1142_1 = 0LL;
                      v637 = (char *)v1163_1 - v1162;
                      v638 = (float *)(4 * ((__int64)((__int64)v1163_1 - v1162) >> 2));
                      *v638 = v630;
                      v638[1] = v627;
                      v638[2] = v631;
                      if ( v1163_1 != (float *)v1162_1 )
                        goto LABEL_547;
                    }
                    break;
                  }
                  v641 = v638;
                  goto LABEL_553;
                }
              }
              else
              {
                v601 = 0LL;
                v602 = (char *)v1163_1 - v1162;
                v603 = (float *)(4 * ((__int64)((__int64)v1163_1 - v1162) >> 2));
                *v603 = v594;
                v603[1] = v591;
                v603[2] = v595;
                if ( v1163_1 != (float *)v1162_1 )
                  goto LABEL_502;
              }
              break;
            }
            v606 = v603;
            goto LABEL_508;
          }
        }
      }
      v1163_8 = 0LL;
      v1105_1 = 0;
      v271 = *((float *)v1102 + 39);
      v1161 = 0LL;
      memset(v1150, 0, sizeof(v1150));
      v1151 = 0u;
      v1152[0] = 0;
      memset(&v1152[2], 0, 34);
      *(_OWORD *)&v1152[40] = 0u;
      memset(v1153, 0, sizeof(v1153));
      v1162 = 0uLL;
      *(_QWORD *)&v1163 = 0LL;
      while ( 2 )
      {
        v1105 = v1105_1;
        v272 = (double)v1105_1 * 3.14159265 * 0.0625;
        sub_C89DC0(&v1126, &v1125, v272);
        n17 = 0;
        v274 = v271 * v1125;
        v275 = v271 * v1126;
        do
        {
          v276 = (double)n17 * 6.28318531 * 0.0625;
          v1142_1 = sub_C89DC0(&v1124, &v1123, v276);
          *(float *)&v277 = v1124;
          v278 = v275 * v1123;
          v279 = v275 * v1124;
          if ( (unsigned __int64)v1163_8 < (unsigned __int64)v1163 )
          {
            *v1163_8 = v278;
            v1163_8[1] = v274;
            v1163_8[2] = v279;
            v1163_8 += 3;
            goto LABEL_204;
          }
          v1162_1 = v1162;
          v280 = (char *)v1163_8 - v1162;
          v281 = 0xAAAAAAAAAAAAAAABLL * ((__int64)((__int64)v1163_8 - v1162) >> 2);
          v282 = v281 + 1;
          if ( v281 + 1 > 0x1555555555555555LL )
          {
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4F18(&v1162);
LABEL_1002:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4F18(&v1162);
LABEL_1004:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4F18(&v1162);
LABEL_1006:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4F18(&v1162);
LABEL_1008:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1010:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1012:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1014:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1016:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1018:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1020:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1022:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C(&v1171);
LABEL_1024:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v452);
LABEL_1026:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v277);
LABEL_1028:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v593);
LABEL_1030:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1032:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v277);
LABEL_1034:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v277);
LABEL_1036:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1038:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1040:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1042:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1044:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1046:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v629);
LABEL_1048:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C((char *)&v1150[1] + 8);
LABEL_1050:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v1096_2);
LABEL_1052:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4F18(v1150);
LABEL_1054:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E4320(v1096_2);
LABEL_1056:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1142_1 = sub_4E507C((char *)&v1150[1] + 8);
LABEL_1058:
            if ( *(_QWORD *)(StatusReg + 40) != v1192 )
              goto LABEL_1092;
            v1043 = sub_4E4320(v315);
            *((_QWORD *)&v1145 + 1) = v1162_1;
            while ( 2 )
            {
              sub_47BA2C(v1150);
              v1046 = v1130;
              if ( v1130 )
                goto LABEL_1074;
LABEL_1063:
              v1047 = v1133;
              if ( !v1133 )
              {
LABEL_1064:
                v1048 = v1136;
                if ( v1136 )
                  goto LABEL_1076;
LABEL_1065:
                v1049 = v1139;
                if ( v1139 )
                  goto LABEL_1077;
LABEL_1066:
                v1142_1 = v1142;
                if ( v1142 )
                  goto LABEL_1078;
LABEL_1067:
                v1050 = v1145;
                if ( (_QWORD)v1145 )
                  goto LABEL_1079;
LABEL_1068:
                v1051 = v1147;
                if ( v1147 )
                  goto LABEL_1088;
LABEL_1069:
                if ( *(_QWORD *)(StatusReg + 40) == v1192 )
                  goto LABEL_1070;
LABEL_1092:
                v1043 = sub_C89D80(v1142_1);
                if ( v1171 )
                {
                  v1172 = (int *)v1171;
                  sub_C83B3C(v1171, v1173 - (_QWORD)v1171);
                }
                if ( (_QWORD)v1162 )
                {
                  *((_QWORD *)&v1162 + 1) = v1162;
                  sub_C83B3C(v1162, v1163 - v1162);
                }
                continue;
              }
              break;
            }
            while ( 2 )
            {
              v1134 = v1047;
              sub_C83B3C(v1047, v1135 - v1047);
              v1048 = v1136;
              if ( !v1136 )
                goto LABEL_1065;
LABEL_1076:
              v1137 = v1048;
              sub_C83B3C(v1048, v1138 - v1048);
              v1049 = v1139;
              if ( !v1139 )
                goto LABEL_1066;
LABEL_1077:
              v1140 = v1049;
              sub_C83B3C(v1049, v1141 - v1049);
              v1142_1 = v1142;
              if ( !v1142 )
                goto LABEL_1067;
LABEL_1078:
              v1143 = v1142_1;
              v1142_1 = sub_C83B3C(v1142_1, v1144 - v1142_1);
              v1050 = v1145;
              if ( !(_QWORD)v1145 )
                goto LABEL_1068;
LABEL_1079:
              v1052 = *((_QWORD *)&v1145 + 1);
              v1053 = v1050;
              if ( *((_QWORD *)&v1145 + 1) != v1050 )
              {
                do
                {
                  v1054 = *(_QWORD *)(v1052 - 144);
                  if ( v1054 )
                  {
                    v1055 = *(_QWORD *)(v1052 - 128);
                    *(_QWORD *)(v1052 - 136) = v1054;
                    sub_C83B3C(v1054, v1055 - v1054);
                  }
                  v1056 = v1052 - 168;
                  v1057 = *(_QWORD *)(v1052 - 168);
                  if ( v1057 )
                  {
                    v1058 = *(_QWORD *)(v1052 - 152);
                    *(_QWORD *)(v1052 - 160) = v1057;
                    sub_C83B3C(v1057, v1058 - v1057);
                  }
                  v1052 -= 168LL;
                }
                while ( v1056 != v1050 );
                v1053 = v1145;
              }
              *((_QWORD *)&v1145 + 1) = v1050;
              v1142_1 = sub_C83B3C(v1053, v1146 - v1053);
              v1051 = v1147;
              if ( !v1147 )
                goto LABEL_1069;
LABEL_1088:
              v1059 = v1148;
              v1060 = v1051;
              if ( v1148 != v1051 )
              {
                do
                {
                  v1059 -= 248;
                  sub_52B114(v1059);
                }
                while ( v1059 != v1051 );
                v1060 = v1147;
              }
              v1148 = v1051;
              v1142_1 = sub_C83B3C(v1060, v1149 - (_QWORD)v1060);
              if ( *(_QWORD *)(StatusReg + 40) != v1192 )
                goto LABEL_1092;
LABEL_1070:
              v1172 = (int *)sub_C85E3C(v1043);
              sub_C83B3C(v1172, v1173 - (_QWORD)v1172);
              if ( (_QWORD)v1162 )
              {
                *((_QWORD *)&v1162 + 1) = v1162;
                sub_C83B3C(v1162, v1163 - v1162);
                v1044 = *((_QWORD *)&v1150[1] + 1);
                if ( *((_QWORD *)&v1150[1] + 1) )
                {
LABEL_1072:
                  *(_QWORD *)&v1151 = v1044;
                  sub_C83B3C(v1044, *((_QWORD *)&v1151 + 1) - v1044);
                  v1045 = *(_QWORD *)&v1150[0];
                  if ( *(_QWORD *)&v1150[0] )
                    goto LABEL_1073;
LABEL_1062:
                  v1046 = v1130;
                  if ( !v1130 )
                    goto LABEL_1063;
                  goto LABEL_1074;
                }
              }
              else
              {
                v1044 = *((_QWORD *)&v1150[1] + 1);
                if ( *((_QWORD *)&v1150[1] + 1) )
                  goto LABEL_1072;
              }
              v1045 = *(_QWORD *)&v1150[0];
              if ( !*(_QWORD *)&v1150[0] )
                goto LABEL_1062;
LABEL_1073:
              *((_QWORD *)&v1150[0] + 1) = v1045;
              sub_C83B3C(v1045, *(_QWORD *)&v1150[1] - v1045);
              v1046 = v1130;
              if ( !v1130 )
                goto LABEL_1063;
LABEL_1074:
              v1131 = v1046;
              sub_C83B3C(v1046, v1132 - v1046);
              v1047 = v1133;
              if ( !v1133 )
                goto LABEL_1064;
              continue;
            }
          }
          v283 = v1163 - v1162;
          if ( 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2) > v282 )
            v282 = 0x5555555555555556LL * ((__int64)(v1163 - v1162) >> 2);
          if ( 0xAAAAAAAAAAAAAAABLL * ((__int64)(v1163 - v1162) >> 2) >= 0xAAAAAAAAAAAAAAALL )
            v284 = 0x1555555555555555LL;
          else
            v284 = v282;
          if ( v284 )
          {
            if ( v284 > 0x1555555555555555LL )
              goto LABEL_1026;
            v1142_1 = sub_C83A84(12 * v284);
            v285 = (char *)v1163_8 - v1162_1;
            v286 = (float *)(v1142_1 + 12 * v281);
            *v286 = v278;
            v286[1] = v274;
            v286[2] = v279;
            if ( v1163_8 == (float *)v1162_1 )
            {
LABEL_221:
              v1163_8 = v286 + 3;
              *(_QWORD *)&v1162 = v286;
              *(_QWORD *)&v1163 = v1142_1 + 12 * v284;
              if ( !v1162_1 )
                goto LABEL_204;
LABEL_222:
              v1142_1 = sub_C83B3C(v1162_1, v283);
              goto LABEL_204;
            }
          }
          else
          {
            v1142_1 = 0LL;
            v285 = (char *)v1163_8 - v1162;
            v286 = (float *)(4 * ((__int64)((__int64)v1163_8 - v1162) >> 2));
            *v286 = v278;
            v286[1] = v274;
            v286[2] = v279;
            if ( v1163_8 == (float *)v1162_1 )
              goto LABEL_221;
          }
          n0x264_2 = (unsigned __int64)(v285 - 12);
          if ( n0x264_2 < 0x264 )
            goto LABEL_216;
          v291 = v1163_8 - 3;
          v292 = &v280[v1142_1];
          v293 = ((unsigned __int64)v1163_8 - v1162_1 - 12) / 0xC;
          v294 = 12 * v293;
          v295 = !is_mul_ok(v293, 0xCuLL);
          if ( &v280[v1142_1 - 12 + -12 * v293] > &v280[v1142_1 - 12] )
            goto LABEL_216;
          if ( v295 )
            goto LABEL_216;
          if ( &v291[v294 / 0xFFFFFFFFFFFFFFFCLL] > v291 )
            goto LABEL_216;
          if ( v295 )
            goto LABEL_216;
          if ( &v292[-v294 - 8] > v292 - 8 )
            goto LABEL_216;
          if ( v295 )
            goto LABEL_216;
          v296 = (unsigned __int64)(v1163_8 - 2);
          if ( &v1163_8[v294 / 0xFFFFFFFFFFFFFFFCLL - 2] > v1163_8 - 2 )
            goto LABEL_216;
          if ( v295 )
            goto LABEL_216;
          if ( &v292[-v294 - 4] > v292 - 4 )
            goto LABEL_216;
          if ( v295 )
            goto LABEL_216;
          v297 = (unsigned __int64)(v1163_8 - 1);
          if ( &v1163_8[v294 / 0xFFFFFFFFFFFFFFFCLL - 1] > v1163_8 - 1 || v295 )
            goto LABEL_216;
          v298 = -12LL * v293;
          v299 = &v280[-12 * v293];
          v1163_9 = (unsigned __int64)&v299[v1142_1 - 4];
          v257 = (unsigned __int64)&v299[v1142_1 - 8] >= v297;
          v301 = &v299[v1142_1];
          v302 = v297 + v298;
          v303 = v257 || v296 + v298 >= (unsigned __int64)&v280[v1142_1 - 4];
          v304 = (unsigned __int64)&v291[(unsigned __int64)v298 / 4];
          v305 = !v303;
          v306 = v1163_9 >= (unsigned __int64)v1163_8 || v302 >= (unsigned __int64)v286;
          v307 = !v306;
          v308 = v304 >= (unsigned __int64)&v280[v1142_1 - 8] || (unsigned __int64)(v301 - 12) >= v296;
          if ( !v308 || v305 || v307 )
          {
LABEL_216:
            v1163_10 = v1163_8;
            v289 = v286;
            do
            {
LABEL_217:
              v290 = *(_QWORD *)(v1163_10 - 3);
              v1163_10 -= 3;
              DWORD1(v277) = HIDWORD(v290);
              *(_QWORD *)(v289 - 3) = v290;
              v289 -= 3;
              *(float *)&v277 = v1163_10[2];
              v289[2] = *(float *)&v277;
            }
            while ( v1163_10 != (float *)v1162_1 );
            goto LABEL_218;
          }
          v309 = (long double *)(v1163_8 - 12);
          v310 = v286 - 12;
          v311 = n0x264_2 / 0xC + 1;
          v312 = v311 & 0x3FFFFFFFFFFFFFFCLL;
          v1163_10 = &v1163_8[-3 * (v311 & 0x3FFFFFFFFFFFFFFCLL)];
          v289 = &v286[-3 * (v311 & 0x3FFFFFFFFFFFFFFCLL)];
          do
          {
            v313 = *v309;
            v277 = v309[1];
            v312 -= 4LL;
            v314 = *((_OWORD *)v309 + 2);
            v309 -= 3;
            v1194.val[2].n128_u64[0] = __PAIR64__(DWORD1(v277), DWORD2(v313));
            v1194.val[2].n128_u64[1] = __PAIR64__(HIDWORD(v314), v314);
            v1194.val[0].n128_u64[0] = __PAIR64__(HIDWORD(v313), LODWORD(v313));
            v1194.val[0].n128_u64[1] = __PAIR64__(DWORD1(v314), DWORD2(v277));
            v1194.val[1] = vrev64q_s32(*(int32x4_t *)&v277);
            v1194.val[1].n128_u32[0] = DWORD1(v313);
            v1194.val[1].n128_u32[3] = DWORD2(v314);
            vst3q_f32(v310, v1194);
            v310 -= 12;
          }
          while ( v312 );
          if ( v311 != (v311 & 0x3FFFFFFFFFFFFFFCLL) )
            goto LABEL_217;
LABEL_218:
          v1163_8 = v286 + 3;
          *(_QWORD *)&v1162 = v289;
          *(_QWORD *)&v1163 = v1142_1 + 12 * v284;
          if ( v1162_1 )
            goto LABEL_222;
LABEL_204:
          ++n17;
          *((_QWORD *)&v1162 + 1) = v1163_8;
        }
        while ( n17 != 17 );
        v1105_1 = v1105 + 1;
        if ( v1105 != 16 )
          continue;
        break;
      }
      v1090_1 = 0;
      v1171 = 0LL;
      v1172 = 0LL;
      v1173 = 0LL;
      while ( 2 )
      {
        v1090 = v1090_1;
        v555 = 0;
        v1109 = 17 * v1090_1;
        while ( 2 )
        {
          v1172_7 = (char *)v1172;
          v557 = v555 + v1109;
          v558 = v555 + v1109 + 17;
          v559 = v555 + v1109 + 1;
          if ( (__int64)(v1173 - (_QWORD)v1172) >= 9 )
          {
            *v1172 = v557;
            *((_DWORD *)v1172_7 + 1) = v558;
            *((_DWORD *)v1172_7 + 2) = v559;
            v1172_8 = (int *)(v1172_7 + 12);
            v1172 = v1172_8;
            goto LABEL_465;
          }
          v1171_13 = v1171;
          v561 = (char *)((char *)v1172 - v1171);
          v1162_1 = ((char *)v1172 - v1171) >> 2;
          if ( (unsigned __int64)(v1162_1 + 3) >> 62 )
            goto LABEL_1008;
          v562 = v1173 - (_QWORD)v1171;
          v563 = (__int64)(v1173 - (_QWORD)v1171) >> 1;
          if ( v563 <= v1162_1 + 3 )
            v563 = v1162_1 + 3;
          if ( v562 >= 0x7FFFFFFFFFFFFFFCLL )
            v564 = 0x3FFFFFFFFFFFFFFFLL;
          else
            v564 = v563;
          if ( !v564 )
          {
            v1142_1 = 0LL;
            v1162_8 = (int *)(4 * v1162_1);
            *v1162_8 = v557;
            v1162_8[1] = v558;
            v1162_8[2] = v559;
            if ( v1171_13 != v1172_7 )
              goto LABEL_453;
LABEL_457:
            v1162_1 = (__int64)v1162_8;
            goto LABEL_463;
          }
          if ( v564 >> 62 )
            goto LABEL_1032;
          v1142_1 = sub_C83A84(4 * v564);
          v1162_8 = (int *)(v1142_1 + 4 * v1162_1);
          *v1162_8 = v557;
          v1162_8[1] = v558;
          v1162_8[2] = v559;
          if ( v1171_13 == v1172_7 )
            goto LABEL_457;
LABEL_453:
          if ( (unsigned __int64)(v561 - 4) < 0x1C )
          {
            v1162_1 = (__int64)v1162_8;
            goto LABEL_462;
          }
          v1162_1 = (__int64)v1162_8;
          if ( (unsigned __int64)&v1171_13[-v1142_1] < 0x20 )
            goto LABEL_1108;
          v567 = ((unsigned __int64)(v561 - 4) >> 2) + 1;
          v568 = 4 * (v567 & 0x7FFFFFFFFFFFFFF8LL);
          v569 = v567 & 0x7FFFFFFFFFFFFFF8LL;
          v1172_7 -= v568;
          v1162_1 = (__int64)&v1162_8[v568 / 0xFFFFFFFFFFFFFFFCLL];
          v570 = (long double *)&v561[(_QWORD)v1171_13 - 16];
          v571 = v1162_8 - 4;
          do
          {
            v572 = *((_OWORD *)v570 - 1);
            v277 = *v570;
            v569 -= 8LL;
            v570 -= 2;
            *((_OWORD *)v571 - 1) = v572;
            *(long double *)v571 = v277;
            v571 -= 8;
          }
          while ( v569 );
          if ( v567 != (v567 & 0x7FFFFFFFFFFFFFF8LL) )
          {
LABEL_1108:
            do
            {
LABEL_462:
              v573 = *((_DWORD *)v1172_7 - 1);
              v1172_7 -= 4;
              *(_DWORD *)(v1162_1 - 4) = v573;
              v1162_1 -= 4LL;
            }
            while ( v1172_7 != v1171_13 );
          }
LABEL_463:
          v1172_8 = v1162_8 + 3;
          v1171 = (char *)v1162_1;
          v1172 = v1162_8 + 3;
          v1173 = v1142_1 + 4 * v564;
          if ( v1171_13 )
          {
            v1142_1 = sub_C83B3C(v1171_13, v562);
            v1172_8 = v1172;
LABEL_465:
            v1162_1 = (__int64)v1171;
          }
          v574 = v557 + 18;
          if ( (__int64)(v1173 - (_QWORD)v1172_8) >= 9 )
          {
            *v1172_8 = v559;
            v1172_8[1] = v558;
            v1172_8[2] = v574;
            v1172 = v1172_8 + 3;
            goto LABEL_442;
          }
          v575 = (char *)v1172_8 - v1162_1;
          v576 = ((__int64)v1172_8 - v1162_1) >> 2;
          if ( (unsigned __int64)(v576 + 3) >> 62 )
            goto LABEL_1010;
          v577 = v1173 - v1162_1;
          v578 = (__int64)(v1173 - v1162_1) >> 1;
          if ( v578 <= v576 + 3 )
            v578 = v576 + 3;
          if ( v577 >= 0x7FFFFFFFFFFFFFFCLL )
            v579 = 0x3FFFFFFFFFFFFFFFLL;
          else
            v579 = v578;
          if ( !v579 )
          {
            v1142_1 = 0LL;
            v1171_15 = (int *)(4 * v576);
            *v1171_15 = v559;
            v1171_15[1] = v558;
            v1171_15[2] = v574;
            if ( (int *)v1162_1 != v1172_8 )
              goto LABEL_476;
LABEL_479:
            v1171_14 = v1171_15;
            goto LABEL_485;
          }
          if ( v579 >> 62 )
            goto LABEL_1034;
          v1142_1 = sub_C83A84(4 * v579);
          v1171_15 = (int *)(v1142_1 + 4 * v576);
          *v1171_15 = v559;
          v1171_15[1] = v558;
          v1171_15[2] = v574;
          if ( (int *)v1162_1 == v1172_8 )
            goto LABEL_479;
LABEL_476:
          if ( (unsigned __int64)(v575 - 4) < 0x1C )
          {
            v1171_14 = v1171_15;
            goto LABEL_484;
          }
          v1171_14 = v1171_15;
          if ( (unsigned __int64)(v1162_1 - v1142_1) < 0x20 )
            goto LABEL_1109;
          v582 = v1171_15 - 4;
          v583 = (long double *)(v1172_8 - 4);
          v584 = ((unsigned __int64)(v575 - 4) >> 2) + 1;
          v585 = 4 * (v584 & 0x7FFFFFFFFFFFFFF8LL);
          v586 = v584 & 0x7FFFFFFFFFFFFFF8LL;
          v1172_8 = (int *)((char *)v1172_8 - v585);
          v1171_14 = &v1171_15[v585 / 0xFFFFFFFFFFFFFFFCLL];
          do
          {
            v587 = *((_OWORD *)v583 - 1);
            v277 = *v583;
            v586 -= 8LL;
            v583 -= 2;
            *((_OWORD *)v582 - 1) = v587;
            *(long double *)v582 = v277;
            v582 -= 8;
          }
          while ( v586 );
          if ( v584 != (v584 & 0x7FFFFFFFFFFFFFF8LL) )
          {
LABEL_1109:
            do
            {
LABEL_484:
              v588 = *--v1172_8;
              *--v1171_14 = v588;
            }
            while ( v1172_8 != (int *)v1162_1 );
          }
LABEL_485:
          v1171 = (char *)v1171_14;
          v1172 = v1171_15 + 3;
          v1173 = v1142_1 + 4 * v579;
          if ( v1162_1 )
            v1142_1 = sub_C83B3C(v1162_1, v577);
LABEL_442:
          if ( ++v555 != 16 )
            continue;
          break;
        }
        v1090_1 = v1090 + 1;
        if ( v1090 != 15 )
          continue;
        break;
      }
      v1162_11 = (float *)*((_QWORD *)&v1162 + 1);
      v669 = v1095.n64_f32[0];
      v668 = *(float *)&v1096;
      v670 = v1098.n64_f32[0];
      v672 = v1100.n64_f32[0];
      v671 = v1101.n64_f32[0];
      if ( (_QWORD)v1162 != *((_QWORD *)&v1162 + 1) )
      {
        v673 = -v1101.n64_f32[0];
        v674 = -v1100.n64_f32[0];
        v675 = -v1099.n64_f32[0];
        n0x23_1 = *((_QWORD *)&v1162 + 1) - v1162 - 12;
        v1162_9 = (float *)v1162;
        *(float *)&v277 = (float)(*(float *)&v1097 * *(float *)&v1097) + -0.5;
        if ( n0x23_1 <= 0x23 )
          goto LABEL_1110;
        v678 = vdupq_lane_s32(v1099, 0);
        v679 = vdupq_lane_s32(v1100, 0);
        v680 = vdupq_lane_s32(v1101, 0);
        v681 = vdupq_lane_s32(*(int32x2_t *)&v277, 0);
        v682 = vdupq_lane_s32(v1095, 0);
        v683 = vdupq_lane_s32(v1098, 0);
        v1162_10 = (float *)v1162;
        v685 = vdupq_lane_s32(*(int32x2_t *)&v1096, 0);
        v686 = n0x23_1 / 0xC + 1;
        v1162_9 = (float *)(v1162 + 12 * (v686 & 0x3FFFFFFFFFFFFFFCLL));
        v687 = v686 & 0x3FFFFFFFFFFFFFFCLL;
        do
        {
          v1198 = vld3q_f32(v1162_10);
          v687 -= 4LL;
          v688 = vaddq_f32(v1198.val[1], v1198.val[1]);
          v689 = vaddq_f32(v1198.val[2], v1198.val[2]);
          v1198.val[0] = vaddq_f32(v1198.val[0], v1198.val[0]);
          v690 = vmlaq_f32(vmlaq_f32(vmulq_n_f32(v688, v1099.n64_f32[0]), v1198.val[0], v679), v689, v680);
          v1198.val[2] = vmlaq_f32(
                           vmlaq_f32(
                             vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v689, v674), v1198.val[0], v680), *(float *)&v1097),
                             v681,
                             v688),
                           v690,
                           v678);
          v691 = vmlaq_f32(
                   vmlaq_f32(
                     vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1198.val[0], v675), v688, v679), *(float *)&v1097),
                     v681,
                     v689),
                   v690,
                   v680);
          v1200.val[0] = vaddq_f32(
                           v682,
                           vmlaq_f32(
                             vmlaq_f32(
                               vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v688, v673), v689, v678), *(float *)&v1097),
                               v681,
                               v1198.val[0]),
                             v690,
                             v679));
          v1200.val[1] = vaddq_f32(v683, v1198.val[2]);
          v1200.val[2] = vaddq_f32(v685, v691);
          vst3q_f32(v1162_10, v1200);
          v1162_10 += 12;
        }
        while ( v687 );
        v669 = v1095.n64_f32[0];
        v668 = *(float *)&v1096;
        v672 = v1100.n64_f32[0];
        v671 = v1101.n64_f32[0];
        v670 = v1098.n64_f32[0];
        if ( v686 != (v686 & 0x3FFFFFFFFFFFFFFCLL) )
        {
LABEL_1110:
          do
          {
            v692 = *v1162_9 + *v1162_9;
            v693 = v1162_9[1] + v1162_9[1];
            v694 = v1162_9[2] + v1162_9[2];
            v695 = (float)((float)(v1099.n64_f32[0] * v693) + (float)(v672 * v692)) + (float)(v671 * v694);
            *v1162_9 = v669
                     + (float)((float)((float)(*(float *)&v1097
                                             * (float)((float)(v693 * v673) + (float)(v1099.n64_f32[0] * v694)))
                                     + (float)(v692 * *(float *)&v277))
                             + (float)(v672 * v695));
            v1162_9[1] = v670
                       + (float)((float)((float)(*(float *)&v1097 * (float)((float)(v694 * v674) + (float)(v671 * v692)))
                                       + (float)(v693 * *(float *)&v277))
                               + (float)(v1099.n64_f32[0] * v695));
            v1162_9[2] = v668
                       + (float)((float)((float)(*(float *)&v1097 * (float)((float)(v692 * v675) + (float)(v672 * v693)))
                                       + (float)(v694 * *(float *)&v277))
                               + (float)(v671 * v695));
            v1162_9 += 3;
          }
          while ( v1162_9 != v1162_11 );
        }
      }
      sub_4E4A28(v1150);
      sub_4E4F2C((char *)&v1150[1] + 8);
      v1152[0] = *((_BYTE *)v1102 + 468);
      *(_OWORD *)&v1152[4] = *((_OWORD *)v1102 + 5);
      v696 = *((_OWORD *)v1102 + 6);
      *(_OWORD *)&v1152[40] = v1127;
      *(_DWORD *)&v1153[24] = 0;
      *(_OWORD *)&v1152[20] = v696;
      v1155 = v1099.n64_u32[0];
      v1158 = v1095.n64_u32[0];
      v1156 = v1101.n64_u32[0];
      v1159 = v1098.n64_u32[0];
      v1154 = v1100.n64_u32[0];
      v1157 = v1097;
      v1160 = LODWORD(v1096);
      v1161 = sub_48BC0C(v1150);
      if ( *((_QWORD *)&v1150[0] + 1) - *(_QWORD *)&v1150[0] != 3468LL )
      {
        v835 = *((_QWORD *)&v1145 + 1);
        if ( *((_QWORD *)&v1145 + 1) < v1146 )
          goto LABEL_758;
        goto LABEL_947;
      }
      v1171_9 = v1171;
      if ( v1171 )
      {
        v1172 = (int *)v1171;
        v698 = v1173 - (_QWORD)v1171;
        goto LABEL_950;
      }
LABEL_951:
      if ( (_QWORD)v1162 )
      {
        *((_QWORD *)&v1162 + 1) = v1162;
        sub_C83B3C(v1162, v1163 - v1162);
      }
      v999 = *((_QWORD *)&v1150[1] + 1);
      if ( *((_QWORD *)&v1150[1] + 1) )
      {
        *(_QWORD *)&v1151 = *((_QWORD *)&v1150[1] + 1);
        v1000 = *((_QWORD *)&v1151 + 1) - *((_QWORD *)&v1150[1] + 1);
        goto LABEL_959;
      }
LABEL_960:
      v1142_1 = *(_QWORD *)&v1150[0];
      if ( *(_QWORD *)&v1150[0] )
        goto LABEL_124;
LABEL_125:
      v1147_4 = v1147;
      v1072_1 = v1072 + 1;
      if ( 0xEF7BDEF7BDEF7BDFLL * (((char *)v1148 - (char *)v1147) >> 5) <= v1072 + 1 )
        goto LABEL_972;
    }
    if ( n3 != 4 )
    {
      if ( n3 != 5 )
      {
        if ( n3 != 6 )
          goto LABEL_125;
        v1075_1 = v1102_1[226];
        v1075 = v1075_1;
        v1069 = *((float *)v1102 + 43);
        v1086 = *((float *)v1102 + 42);
        v1081 = *((float *)v1102 + 44);
        v1104 = v1102[227];
        v1161 = 0LL;
        v1152[0] = 0;
        memset(v1150, 0, sizeof(v1150));
        v1151 = 0u;
        memset(&v1152[2], 0, 34);
        *(_OWORD *)&v1152[40] = 0u;
        memset(v1153, 0, sizeof(v1153));
        if ( !v1075_1
          || !(_DWORD)v1104
          || *((_QWORD *)v1102 + 103) == *((_QWORD *)v1102 + 104)
          || v1075_1 > 0x800
          || (unsigned int)v1104 > 0x800
          || (unsigned int)v1104 * v1075_1 > 0x1E8480 )
        {
          goto LABEL_960;
        }
        v1142_1 = sub_C83A84(12LL * (unsigned int)v1104 * v1075_1);
        v214 = v1098.n64_f32[0];
        v1142_2 = (float *)v1142_1;
        v216 = 0LL;
        *(_QWORD *)&v1150[0] = v1142_1;
        v217 = (float)(*(float *)&v1097 * *(float *)&v1097) + -0.5;
        *((_QWORD *)&v1150[0] + 1) = v1142_1;
        *(_QWORD *)&v1150[1] = v1142_1 + 12LL * (unsigned int)(v1104 * v1075);
LABEL_143:
        v218 = v216;
        v1104_1 = 0LL;
        v220 = 4 * v216 * v1104;
        v221 = (float)(v1069 * (float)(unsigned int)v216) + (float)(v1069 * (float)(unsigned int)v216);
        while ( 1 )
        {
          while ( 1 )
          {
            v222 = v1086 * (float)*(__int16 *)(*((_QWORD *)v1102 + 103) + 4 * v1104_1 + v220);
            v223 = v222 + v222;
            v224 = (float)(v1081 * (float)(unsigned int)v1104_1) + (float)(v1081 * (float)(unsigned int)v1104_1);
            v225 = (float)(v224 * (float)-v1100.n64_f32[0]) + (float)(v1101.n64_f32[0] * v221);
            v226 = *(float *)&v1097
                 * (float)((float)(v223 * (float)-v1101.n64_f32[0]) + (float)(v1099.n64_f32[0] * v224));
            v227 = (float)((float)(v1099.n64_f32[0] * v223) + (float)(v1100.n64_f32[0] * v221))
                 + (float)(v1101.n64_f32[0] * v224);
            v228 = (float)((float)(*(float *)&v1097
                                 * (float)((float)(v221 * (float)-v1099.n64_f32[0]) + (float)(v1100.n64_f32[0] * v223)))
                         + (float)(v224 * v217))
                 + (float)(v1101.n64_f32[0] * v227);
            v229 = v1095.n64_f32[0] + (float)((float)(v226 + (float)(v221 * v217)) + (float)(v1100.n64_f32[0] * v227));
            v230 = v214
                 + (float)((float)((float)(*(float *)&v1097 * v225) + (float)(v223 * v217))
                         + (float)(v1099.n64_f32[0] * v227));
            v1096_2 = v1096;
            v232 = *(float *)&v1096 + v228;
            if ( (unsigned __int64)v1142_2 >= *(_QWORD *)&v1150[1] )
              break;
            *v1142_2 = v229;
            v1142_2[1] = v230;
            v1142_2[2] = v232;
            v1142_2 += 3;
            ++v1104_1;
            v214 = v1098.n64_f32[0];
            *((_QWORD *)&v1150[0] + 1) = v1142_2;
            if ( v1104_1 == v1104 )
              goto LABEL_142;
          }
          v1162_1 = *(_QWORD *)&v1150[0];
          v234 = (char *)v1142_2 - *(_QWORD *)&v1150[0];
          v235 = 0xAAAAAAAAAAAAAAABLL * (((__int64)v1142_2 - *(_QWORD *)&v1150[0]) >> 2);
          v236 = v235 + 1;
          if ( v235 + 1 > 0x1555555555555555LL )
            goto LABEL_1052;
          v237 = *(_QWORD *)&v1150[1] - *(_QWORD *)&v1150[0];
          if ( 0x5555555555555556LL * ((__int64)(*(_QWORD *)&v1150[1] - *(_QWORD *)&v1150[0]) >> 2) > v236 )
            v236 = 0x5555555555555556LL * ((__int64)(*(_QWORD *)&v1150[1] - *(_QWORD *)&v1150[0]) >> 2);
          if ( 0xAAAAAAAAAAAAAAABLL * ((__int64)(*(_QWORD *)&v1150[1] - *(_QWORD *)&v1150[0]) >> 2) >= 0xAAAAAAAAAAAAAAALL )
            v238 = 0x1555555555555555LL;
          else
            v238 = v236;
          if ( v238 )
          {
            if ( v238 > 0x1555555555555555LL )
              goto LABEL_1054;
            v1142_1 = sub_C83A84(12 * v238);
            v239 = (char *)v1142_2 - v1162_1;
            v240 = (float *)(v1142_1 + 12 * v235);
            *v240 = v229;
            v240[1] = v230;
            v240[2] = v232;
            if ( v1142_2 == (float *)v1162_1 )
            {
LABEL_160:
              v243 = v240;
              goto LABEL_161;
            }
          }
          else
          {
            v1142_1 = 0LL;
            v239 = (char *)v1142_2 - *(_QWORD *)&v1150[0];
            v240 = (float *)(4 * (((__int64)v1142_2 - *(_QWORD *)&v1150[0]) >> 2));
            *v240 = v229;
            v240[1] = v230;
            v240[2] = v232;
            if ( v1142_2 == (float *)v1162_1 )
              goto LABEL_160;
          }
          n0x264_3 = (unsigned __int64)(v239 - 12);
          if ( n0x264_3 < 0x264 )
            goto LABEL_156;
          v245 = v1142_2 - 3;
          v246 = &v234[v1142_1];
          v247 = ((unsigned __int64)v1142_2 - v1162_1 - 12) / 0xC;
          v248 = 12 * v247;
          v249 = !is_mul_ok(v247, 0xCuLL);
          if ( &v234[v1142_1 - 12 + -12 * v247] > &v234[v1142_1 - 12] )
            goto LABEL_156;
          if ( v249 )
            goto LABEL_156;
          if ( &v245[v248 / 0xFFFFFFFFFFFFFFFCLL] > v245 )
            goto LABEL_156;
          if ( v249 )
            goto LABEL_156;
          if ( &v246[-v248 - 8] > v246 - 8 )
            goto LABEL_156;
          if ( v249 )
            goto LABEL_156;
          v250 = (unsigned __int64)(v1142_2 - 2);
          if ( &v1142_2[v248 / 0xFFFFFFFFFFFFFFFCLL - 2] > v1142_2 - 2 )
            goto LABEL_156;
          if ( v249 )
            goto LABEL_156;
          if ( &v246[-v248 - 4] > v246 - 4 )
            goto LABEL_156;
          if ( v249 )
            goto LABEL_156;
          v251 = (unsigned __int64)(v1142_2 - 1);
          if ( &v1142_2[v248 / 0xFFFFFFFFFFFFFFFCLL - 1] > v1142_2 - 1 || v249 )
            goto LABEL_156;
          v252 = -12LL * v247;
          v253 = &v234[-12 * v247];
          v1142_3 = (unsigned __int64)&v253[v1142_1 - 4];
          v257 = (unsigned __int64)&v253[v1142_1 - 8] >= v251;
          v255 = &v253[v1142_1];
          v256 = v251 + v252;
          v257 = v257 || v250 + v252 >= (unsigned __int64)&v234[v1142_1 - 4];
          v258 = (unsigned __int64)&v245[(unsigned __int64)v252 / 4];
          v259 = !v257;
          v260 = v1142_3 >= (unsigned __int64)v1142_2 || v256 >= (unsigned __int64)v240;
          v261 = !v260;
          v262 = v258 >= (unsigned __int64)&v234[v1142_1 - 8] || (unsigned __int64)(v255 - 12) >= v250;
          if ( !v262 || v259 || v261 )
          {
LABEL_156:
            v1142_4 = v1142_2;
            v243 = v240;
          }
          else
          {
            v263 = (long double *)(v1142_2 - 12);
            v264 = v240 - 12;
            v265 = n0x264_3 / 0xC + 1;
            v266 = v265 & 0x3FFFFFFFFFFFFFFCLL;
            v1142_4 = &v1142_2[-3 * (v265 & 0x3FFFFFFFFFFFFFFCLL)];
            v243 = &v240[-3 * (v265 & 0x3FFFFFFFFFFFFFFCLL)];
            do
            {
              v267 = *v263;
              v1096_2 = v263[1];
              v266 -= 4LL;
              v268 = *((_OWORD *)v263 + 2);
              v263 -= 3;
              v1193.val[2].n128_u64[0] = __PAIR64__(DWORD1(v1096_2), DWORD2(v267));
              v1193.val[2].n128_u64[1] = __PAIR64__(HIDWORD(v268), v268);
              v1193.val[0].n128_u64[0] = __PAIR64__(HIDWORD(v267), LODWORD(v267));
              v1193.val[0].n128_u64[1] = __PAIR64__(DWORD1(v268), DWORD2(v1096_2));
              v1193.val[1] = vrev64q_s32(*(int32x4_t *)&v1096_2);
              v1193.val[1].n128_u32[0] = DWORD1(v267);
              v1193.val[1].n128_u32[3] = DWORD2(v268);
              vst3q_f32(v264, v1193);
              v264 -= 12;
            }
            while ( v266 );
            if ( v265 == (v265 & 0x3FFFFFFFFFFFFFFCLL) )
              goto LABEL_161;
          }
          do
          {
            v244 = *(_QWORD *)(v1142_4 - 3);
            v1142_4 -= 3;
            DWORD1(v1096_2) = HIDWORD(v244);
            *(_QWORD *)(v243 - 3) = v244;
            v243 -= 3;
            *(float *)&v1096_2 = v1142_4[2];
            v243[2] = *(float *)&v1096_2;
          }
          while ( v1142_4 != (float *)v1162_1 );
LABEL_161:
          v1142_2 = v240 + 3;
          *(_QWORD *)&v1150[0] = v243;
          *((_QWORD *)&v1150[0] + 1) = v240 + 3;
          *(_QWORD *)&v1150[1] = v1142_1 + 12 * v238;
          if ( v1162_1 )
            v1142_1 = sub_C83B3C(v1162_1, v237);
          ++v1104_1;
          v214 = v1098.n64_f32[0];
          *((_QWORD *)&v1150[0] + 1) = v1142_2;
          if ( v1104_1 == v1104 )
          {
LABEL_142:
            v216 = v218 + 1;
            if ( v218 + 1 != v1075 )
              goto LABEL_143;
            v1079 = v1075 - 1;
            if ( v1079 )
            {
              v872 = 0;
              while ( (_DWORD)v1104 == 1 )
              {
LABEL_787:
                if ( ++v872 == v1079 )
                  goto LABEL_955;
              }
              v1151_2 = (_DWORD *)v1151;
              v874 = 0;
              while ( 2 )
              {
                v1162_26 = *((_QWORD *)&v1151 + 1);
                v876 = v874 + v872 * v1104;
                if ( (unsigned __int64)v1151_2 < *((_QWORD *)&v1151 + 1) )
                {
                  *v1151_2 = v876;
                  v1162_13 = v1151_2 + 1;
                  goto LABEL_808;
                }
                v1162_1 = *((_QWORD *)&v1150[1] + 1);
                v878 = (char *)v1151_2 - *((_QWORD *)&v1150[1] + 1);
                v879 = ((__int64)v1151_2 - *((_QWORD *)&v1150[1] + 1)) >> 2;
                if ( (unsigned __int64)(v879 + 1) >> 62 )
                  goto LABEL_1048;
                v880 = *((_QWORD *)&v1151 + 1) - *((_QWORD *)&v1150[1] + 1);
                v881 = (__int64)(*((_QWORD *)&v1151 + 1) - *((_QWORD *)&v1150[1] + 1)) >> 1;
                if ( v881 <= v879 + 1 )
                  v881 = v879 + 1;
                if ( v880 >= 0x7FFFFFFFFFFFFFFCLL )
                  v882 = 0x3FFFFFFFFFFFFFFFLL;
                else
                  v882 = v881;
                if ( v882 )
                {
                  if ( v882 >> 62 )
                    goto LABEL_1050;
                  v1142_1 = sub_C83A84(4 * v882);
                  v883 = (_DWORD *)(v1142_1 + 4 * v879);
                  v884 = (char *)v1151_2 - v1162_1;
                  *v883 = v876;
                  v1162_13 = v883 + 1;
                  if ( v1151_2 != (_DWORD *)v1162_1 )
                  {
LABEL_803:
                    n0x9C = (unsigned __int64)(v884 - 4);
                    if ( n0x9C < 0x9C
                      || (v957 = ((unsigned __int64)v1151_2 - v1162_1 - 4) & 0xFFFFFFFFFFFFFFFCLL,
                          &v878[v1142_1 - 4 - v957] > &v878[v1142_1 - 4])
                      || (_DWORD *)((char *)v1151_2 - v957 - 4) > v1151_2 - 1
                      || (unsigned __int64)((char *)v1151_2 - v1142_1 - v878) < 0x20 )
                    {
                      v1151_3 = v1151_2;
                      v887 = v883;
                    }
                    else
                    {
                      v958 = (long double *)(v1151_2 - 4);
                      v959 = (n0x9C >> 2) + 1;
                      v960 = 4 * (v959 & 0x7FFFFFFFFFFFFFF8LL);
                      v961 = v959 & 0x7FFFFFFFFFFFFFF8LL;
                      v1151_3 = &v1151_2[v960 / 0xFFFFFFFFFFFFFFFCLL];
                      v887 = &v883[v960 / 0xFFFFFFFFFFFFFFFCLL];
                      v962 = v883 - 4;
                      do
                      {
                        v963 = *((_OWORD *)v958 - 1);
                        v1096_2 = *v958;
                        v961 -= 8LL;
                        v958 -= 2;
                        *(v962 - 1) = v963;
                        *v962 = *(_OWORD *)&v1096_2;
                        v962 -= 2;
                      }
                      while ( v961 );
                      if ( v959 == (v959 & 0x7FFFFFFFFFFFFFF8LL) )
                      {
LABEL_806:
                        v1162_26 = v1142_1 + 4 * v882;
                        *((_QWORD *)&v1150[1] + 1) = v887;
                        *(_QWORD *)&v1151 = v1162_13;
                        *((_QWORD *)&v1151 + 1) = v1162_26;
                        if ( v1162_1 )
                          goto LABEL_807;
                        goto LABEL_808;
                      }
                    }
                    do
                    {
                      v888 = *--v1151_3;
                      *--v887 = v888;
                    }
                    while ( v1151_3 != (_DWORD *)v1162_1 );
                    goto LABEL_806;
                  }
                }
                else
                {
                  v1142_1 = 0LL;
                  v883 = (_DWORD *)(4 * v879);
                  v884 = (char *)v1151_2 - *((_QWORD *)&v1150[1] + 1);
                  v951 = (_DWORD *)(4 * v879);
                  *v951 = v876;
                  v1162_13 = v951 + 1;
                  if ( v1151_2 != (_DWORD *)v1162_1 )
                    goto LABEL_803;
                }
                v1162_26 = v1142_1 + 4 * v882;
                *((_QWORD *)&v1150[1] + 1) = v883;
                *(_QWORD *)&v1151 = v1162_13;
                *((_QWORD *)&v1151 + 1) = v1162_26;
                if ( v1162_1 )
                {
LABEL_807:
                  v1142_1 = sub_C83B3C(v1162_1, v880);
                  v1162_26 = *((_QWORD *)&v1151 + 1);
                }
LABEL_808:
                v889 = v876 + 1;
                *(_QWORD *)&v1151 = v1162_13;
                if ( (unsigned __int64)v1162_13 < v1162_26 )
                {
                  *v1162_13 = v889;
                  v1162_15 = v1162_13 + 1;
                  goto LABEL_824;
                }
                v1162_1 = *((_QWORD *)&v1150[1] + 1);
                v891 = (char *)v1162_13 - *((_QWORD *)&v1150[1] + 1);
                v892 = ((__int64)v1162_13 - *((_QWORD *)&v1150[1] + 1)) >> 2;
                if ( (unsigned __int64)(v892 + 1) >> 62 )
                  goto LABEL_1048;
                v893 = v1162_26 - *((_QWORD *)&v1150[1] + 1);
                v894 = (__int64)(v1162_26 - *((_QWORD *)&v1150[1] + 1)) >> 1;
                if ( v894 <= v892 + 1 )
                  v894 = v892 + 1;
                if ( v893 >= 0x7FFFFFFFFFFFFFFCLL )
                  v895 = 0x3FFFFFFFFFFFFFFFLL;
                else
                  v895 = v894;
                if ( v895 )
                {
                  if ( v895 >> 62 )
                    goto LABEL_1050;
                  v1142_1 = sub_C83A84(4 * v895);
                  v896 = (_DWORD *)(v1142_1 + 4 * v892);
                  v897 = (char *)v1162_13 - v1162_1;
                  *v896 = v889;
                  v1162_15 = v896 + 1;
                  if ( v1162_13 != (_DWORD *)v1162_1 )
                  {
LABEL_819:
                    n0x9C_1 = (unsigned __int64)(v897 - 4);
                    if ( n0x9C_1 < 0x9C
                      || (v964 = ((unsigned __int64)v1162_13 - v1162_1 - 4) & 0xFFFFFFFFFFFFFFFCLL,
                          &v891[v1142_1 - 4 - v964] > &v891[v1142_1 - 4])
                      || (_DWORD *)((char *)v1162_13 - v964 - 4) > v1162_13 - 1
                      || (unsigned __int64)((char *)v1162_13 - v1142_1 - v891) < 0x20 )
                    {
                      v1162_12 = v1162_13;
                      v900 = v896;
                    }
                    else
                    {
                      v965 = (long double *)(v1162_13 - 4);
                      v966 = (n0x9C_1 >> 2) + 1;
                      v967 = 4 * (v966 & 0x7FFFFFFFFFFFFFF8LL);
                      v968 = v966 & 0x7FFFFFFFFFFFFFF8LL;
                      v1162_12 = &v1162_13[v967 / 0xFFFFFFFFFFFFFFFCLL];
                      v900 = &v896[v967 / 0xFFFFFFFFFFFFFFFCLL];
                      v969 = v896 - 4;
                      do
                      {
                        v970 = *((_OWORD *)v965 - 1);
                        v1096_2 = *v965;
                        v968 -= 8LL;
                        v965 -= 2;
                        *(v969 - 1) = v970;
                        *v969 = *(_OWORD *)&v1096_2;
                        v969 -= 2;
                      }
                      while ( v968 );
                      if ( v966 == (v966 & 0x7FFFFFFFFFFFFFF8LL) )
                      {
LABEL_822:
                        v1162_26 = v1142_1 + 4 * v895;
                        *((_QWORD *)&v1150[1] + 1) = v900;
                        *(_QWORD *)&v1151 = v1162_15;
                        *((_QWORD *)&v1151 + 1) = v1162_26;
                        if ( v1162_1 )
                          goto LABEL_823;
                        goto LABEL_824;
                      }
                    }
                    do
                    {
                      v901 = *--v1162_12;
                      *--v900 = v901;
                    }
                    while ( v1162_12 != (_DWORD *)v1162_1 );
                    goto LABEL_822;
                  }
                }
                else
                {
                  v1142_1 = 0LL;
                  v896 = (_DWORD *)(4 * v892);
                  v897 = (char *)v1162_13 - *((_QWORD *)&v1150[1] + 1);
                  v952 = (_DWORD *)(4 * v892);
                  *v952 = v889;
                  v1162_15 = v952 + 1;
                  if ( v1162_13 != (_DWORD *)v1162_1 )
                    goto LABEL_819;
                }
                v1162_26 = v1142_1 + 4 * v895;
                *((_QWORD *)&v1150[1] + 1) = v896;
                *(_QWORD *)&v1151 = v1162_15;
                *((_QWORD *)&v1151 + 1) = v1162_26;
                if ( v1162_1 )
                {
LABEL_823:
                  v1142_1 = sub_C83B3C(v1162_1, v893);
                  v1162_26 = *((_QWORD *)&v1151 + 1);
                }
LABEL_824:
                *(_QWORD *)&v1151 = v1162_15;
                v902 = v876 + v1104;
                if ( (unsigned __int64)v1162_15 < v1162_26 )
                {
                  *v1162_15 = v902;
                  v1162_17 = v1162_15 + 1;
                  goto LABEL_840;
                }
                v1162_1 = *((_QWORD *)&v1150[1] + 1);
                v904 = (char *)v1162_15 - *((_QWORD *)&v1150[1] + 1);
                v905 = ((__int64)v1162_15 - *((_QWORD *)&v1150[1] + 1)) >> 2;
                if ( (unsigned __int64)(v905 + 1) >> 62 )
                  goto LABEL_1048;
                v906 = v1162_26 - *((_QWORD *)&v1150[1] + 1);
                v907 = (__int64)(v1162_26 - *((_QWORD *)&v1150[1] + 1)) >> 1;
                if ( v907 <= v905 + 1 )
                  v907 = v905 + 1;
                if ( v906 >= 0x7FFFFFFFFFFFFFFCLL )
                  v908 = 0x3FFFFFFFFFFFFFFFLL;
                else
                  v908 = v907;
                if ( v908 )
                {
                  if ( v908 >> 62 )
                    goto LABEL_1050;
                  v1142_1 = sub_C83A84(4 * v908);
                  v909 = (_DWORD *)(v1142_1 + 4 * v905);
                  v910 = (char *)v1162_15 - v1162_1;
                  *v909 = v902;
                  v1162_17 = v909 + 1;
                  if ( v1162_15 != (_DWORD *)v1162_1 )
                  {
LABEL_835:
                    n0x9C_2 = (unsigned __int64)(v910 - 4);
                    if ( n0x9C_2 < 0x9C
                      || (v971 = ((unsigned __int64)v1162_15 - v1162_1 - 4) & 0xFFFFFFFFFFFFFFFCLL,
                          &v904[v1142_1 - 4 - v971] > &v904[v1142_1 - 4])
                      || (_DWORD *)((char *)v1162_15 - v971 - 4) > v1162_15 - 1
                      || (unsigned __int64)((char *)v1162_15 - v1142_1 - v904) < 0x20 )
                    {
                      v1162_14 = v1162_15;
                      v913 = v909;
                    }
                    else
                    {
                      v972 = (long double *)(v1162_15 - 4);
                      v973 = (n0x9C_2 >> 2) + 1;
                      v974 = 4 * (v973 & 0x7FFFFFFFFFFFFFF8LL);
                      v975 = v973 & 0x7FFFFFFFFFFFFFF8LL;
                      v1162_14 = &v1162_15[v974 / 0xFFFFFFFFFFFFFFFCLL];
                      v913 = &v909[v974 / 0xFFFFFFFFFFFFFFFCLL];
                      v976 = v909 - 4;
                      do
                      {
                        v977 = *((_OWORD *)v972 - 1);
                        v1096_2 = *v972;
                        v975 -= 8LL;
                        v972 -= 2;
                        *(v976 - 1) = v977;
                        *v976 = *(_OWORD *)&v1096_2;
                        v976 -= 2;
                      }
                      while ( v975 );
                      if ( v973 == (v973 & 0x7FFFFFFFFFFFFFF8LL) )
                      {
LABEL_838:
                        v1162_26 = v1142_1 + 4 * v908;
                        *((_QWORD *)&v1150[1] + 1) = v913;
                        *(_QWORD *)&v1151 = v1162_17;
                        *((_QWORD *)&v1151 + 1) = v1162_26;
                        if ( v1162_1 )
                          goto LABEL_839;
                        goto LABEL_840;
                      }
                    }
                    do
                    {
                      v914 = *--v1162_14;
                      *--v913 = v914;
                    }
                    while ( v1162_14 != (_DWORD *)v1162_1 );
                    goto LABEL_838;
                  }
                }
                else
                {
                  v1142_1 = 0LL;
                  v909 = (_DWORD *)(4 * v905);
                  v910 = (char *)v1162_15 - *((_QWORD *)&v1150[1] + 1);
                  v953 = (_DWORD *)(4 * v905);
                  *v953 = v902;
                  v1162_17 = v953 + 1;
                  if ( v1162_15 != (_DWORD *)v1162_1 )
                    goto LABEL_835;
                }
                v1162_26 = v1142_1 + 4 * v908;
                *((_QWORD *)&v1150[1] + 1) = v909;
                *(_QWORD *)&v1151 = v1162_17;
                *((_QWORD *)&v1151 + 1) = v1162_26;
                if ( v1162_1 )
                {
LABEL_839:
                  v1142_1 = sub_C83B3C(v1162_1, v906);
                  v1162_26 = *((_QWORD *)&v1151 + 1);
                }
LABEL_840:
                *(_QWORD *)&v1151 = v1162_17;
                if ( (unsigned __int64)v1162_17 < v1162_26 )
                {
                  *v1162_17 = v889;
                  v1162_19 = v1162_17 + 1;
                  goto LABEL_856;
                }
                v1162_1 = *((_QWORD *)&v1150[1] + 1);
                v916 = (char *)v1162_17 - *((_QWORD *)&v1150[1] + 1);
                v917 = ((__int64)v1162_17 - *((_QWORD *)&v1150[1] + 1)) >> 2;
                if ( (unsigned __int64)(v917 + 1) >> 62 )
                  goto LABEL_1048;
                v918 = v1162_26 - *((_QWORD *)&v1150[1] + 1);
                v919 = (__int64)(v1162_26 - *((_QWORD *)&v1150[1] + 1)) >> 1;
                if ( v919 <= v917 + 1 )
                  v919 = v917 + 1;
                if ( v918 >= 0x7FFFFFFFFFFFFFFCLL )
                  v920 = 0x3FFFFFFFFFFFFFFFLL;
                else
                  v920 = v919;
                if ( v920 )
                {
                  if ( v920 >> 62 )
                    goto LABEL_1050;
                  v1142_1 = sub_C83A84(4 * v920);
                  v921 = (_DWORD *)(v1142_1 + 4 * v917);
                  v922 = (char *)v1162_17 - v1162_1;
                  *v921 = v889;
                  v1162_19 = v921 + 1;
                  if ( v1162_17 != (_DWORD *)v1162_1 )
                  {
LABEL_851:
                    n0x9C_3 = (unsigned __int64)(v922 - 4);
                    if ( n0x9C_3 < 0x9C
                      || (v978 = ((unsigned __int64)v1162_17 - v1162_1 - 4) & 0xFFFFFFFFFFFFFFFCLL,
                          &v916[v1142_1 - 4 - v978] > &v916[v1142_1 - 4])
                      || (_DWORD *)((char *)v1162_17 - v978 - 4) > v1162_17 - 1
                      || (unsigned __int64)((char *)v1162_17 - v1142_1 - v916) < 0x20 )
                    {
                      v1162_16 = v1162_17;
                      v925 = v921;
                    }
                    else
                    {
                      v979 = (long double *)(v1162_17 - 4);
                      v980 = (n0x9C_3 >> 2) + 1;
                      v981 = 4 * (v980 & 0x7FFFFFFFFFFFFFF8LL);
                      v982 = v980 & 0x7FFFFFFFFFFFFFF8LL;
                      v1162_16 = &v1162_17[v981 / 0xFFFFFFFFFFFFFFFCLL];
                      v925 = &v921[v981 / 0xFFFFFFFFFFFFFFFCLL];
                      v983 = v921 - 4;
                      do
                      {
                        v984 = *((_OWORD *)v979 - 1);
                        v1096_2 = *v979;
                        v982 -= 8LL;
                        v979 -= 2;
                        *(v983 - 1) = v984;
                        *v983 = *(_OWORD *)&v1096_2;
                        v983 -= 2;
                      }
                      while ( v982 );
                      if ( v980 == (v980 & 0x7FFFFFFFFFFFFFF8LL) )
                      {
LABEL_854:
                        v1162_26 = v1142_1 + 4 * v920;
                        *((_QWORD *)&v1150[1] + 1) = v925;
                        *(_QWORD *)&v1151 = v1162_19;
                        *((_QWORD *)&v1151 + 1) = v1162_26;
                        if ( v1162_1 )
                          goto LABEL_855;
                        goto LABEL_856;
                      }
                    }
                    do
                    {
                      v926 = *--v1162_16;
                      *--v925 = v926;
                    }
                    while ( v1162_16 != (_DWORD *)v1162_1 );
                    goto LABEL_854;
                  }
                }
                else
                {
                  v1142_1 = 0LL;
                  v921 = (_DWORD *)(4 * v917);
                  v922 = (char *)v1162_17 - *((_QWORD *)&v1150[1] + 1);
                  v954 = (_DWORD *)(4 * v917);
                  *v954 = v889;
                  v1162_19 = v954 + 1;
                  if ( v1162_17 != (_DWORD *)v1162_1 )
                    goto LABEL_851;
                }
                v1162_26 = v1142_1 + 4 * v920;
                *((_QWORD *)&v1150[1] + 1) = v921;
                *(_QWORD *)&v1151 = v1162_19;
                *((_QWORD *)&v1151 + 1) = v1162_26;
                if ( v1162_1 )
                {
LABEL_855:
                  v1142_1 = sub_C83B3C(v1162_1, v918);
                  v1162_26 = *((_QWORD *)&v1151 + 1);
                }
LABEL_856:
                v927 = v902 + 1;
                *(_QWORD *)&v1151 = v1162_19;
                if ( (unsigned __int64)v1162_19 < v1162_26 )
                {
                  *v1162_19 = v927;
                  v1162_21 = v1162_19 + 1;
                  goto LABEL_872;
                }
                v1162_1 = *((_QWORD *)&v1150[1] + 1);
                v929 = (char *)v1162_19 - *((_QWORD *)&v1150[1] + 1);
                v930 = ((__int64)v1162_19 - *((_QWORD *)&v1150[1] + 1)) >> 2;
                if ( (unsigned __int64)(v930 + 1) >> 62 )
                  goto LABEL_1048;
                v931 = v1162_26 - *((_QWORD *)&v1150[1] + 1);
                v932 = (__int64)(v1162_26 - *((_QWORD *)&v1150[1] + 1)) >> 1;
                if ( v932 <= v930 + 1 )
                  v932 = v930 + 1;
                if ( v931 >= 0x7FFFFFFFFFFFFFFCLL )
                  v933 = 0x3FFFFFFFFFFFFFFFLL;
                else
                  v933 = v932;
                if ( v933 )
                {
                  if ( v933 >> 62 )
                    goto LABEL_1050;
                  v1142_1 = sub_C83A84(4 * v933);
                  v934 = (_DWORD *)(v1142_1 + 4 * v930);
                  v935 = (char *)v1162_19 - v1162_1;
                  *v934 = v927;
                  v1162_21 = v934 + 1;
                  if ( v1162_19 != (_DWORD *)v1162_1 )
                  {
LABEL_867:
                    n0x9C_4 = (unsigned __int64)(v935 - 4);
                    if ( n0x9C_4 < 0x9C
                      || (v985 = ((unsigned __int64)v1162_19 - v1162_1 - 4) & 0xFFFFFFFFFFFFFFFCLL,
                          &v929[v1142_1 - 4 - v985] > &v929[v1142_1 - 4])
                      || (_DWORD *)((char *)v1162_19 - v985 - 4) > v1162_19 - 1
                      || (unsigned __int64)((char *)v1162_19 - v1142_1 - v929) < 0x20 )
                    {
                      v1162_18 = v1162_19;
                      v938 = v934;
                    }
                    else
                    {
                      v986 = (long double *)(v1162_19 - 4);
                      v987 = (n0x9C_4 >> 2) + 1;
                      v988 = 4 * (v987 & 0x7FFFFFFFFFFFFFF8LL);
                      v989 = v987 & 0x7FFFFFFFFFFFFFF8LL;
                      v1162_18 = &v1162_19[v988 / 0xFFFFFFFFFFFFFFFCLL];
                      v938 = &v934[v988 / 0xFFFFFFFFFFFFFFFCLL];
                      v990 = v934 - 4;
                      do
                      {
                        v991 = *((_OWORD *)v986 - 1);
                        v1096_2 = *v986;
                        v989 -= 8LL;
                        v986 -= 2;
                        *(v990 - 1) = v991;
                        *v990 = *(_OWORD *)&v1096_2;
                        v990 -= 2;
                      }
                      while ( v989 );
                      if ( v987 == (v987 & 0x7FFFFFFFFFFFFFF8LL) )
                      {
LABEL_870:
                        v1162_26 = v1142_1 + 4 * v933;
                        *((_QWORD *)&v1150[1] + 1) = v938;
                        *(_QWORD *)&v1151 = v1162_21;
                        *((_QWORD *)&v1151 + 1) = v1162_26;
                        if ( v1162_1 )
                          goto LABEL_871;
                        goto LABEL_872;
                      }
                    }
                    do
                    {
                      v939 = *--v1162_18;
                      *--v938 = v939;
                    }
                    while ( v1162_18 != (_DWORD *)v1162_1 );
                    goto LABEL_870;
                  }
                }
                else
                {
                  v1142_1 = 0LL;
                  v934 = (_DWORD *)(4 * v930);
                  v935 = (char *)v1162_19 - *((_QWORD *)&v1150[1] + 1);
                  v955 = (_DWORD *)(4 * v930);
                  *v955 = v927;
                  v1162_21 = v955 + 1;
                  if ( v1162_19 != (_DWORD *)v1162_1 )
                    goto LABEL_867;
                }
                v1162_26 = v1142_1 + 4 * v933;
                *((_QWORD *)&v1150[1] + 1) = v934;
                *(_QWORD *)&v1151 = v1162_21;
                *((_QWORD *)&v1151 + 1) = v1162_26;
                if ( v1162_1 )
                {
LABEL_871:
                  v1142_1 = sub_C83B3C(v1162_1, v931);
                  v1162_26 = *((_QWORD *)&v1151 + 1);
                }
LABEL_872:
                *(_QWORD *)&v1151 = v1162_21;
                if ( (unsigned __int64)v1162_21 < v1162_26 )
                {
                  *v1162_21 = v902;
                  v1151_2 = v1162_21 + 1;
                  goto LABEL_791;
                }
                v1162_1 = *((_QWORD *)&v1150[1] + 1);
                v940 = (char *)v1162_21 - *((_QWORD *)&v1150[1] + 1);
                v941 = ((__int64)v1162_21 - *((_QWORD *)&v1150[1] + 1)) >> 2;
                if ( (unsigned __int64)(v941 + 1) >> 62 )
                  goto LABEL_1048;
                v942 = v1162_26 - *((_QWORD *)&v1150[1] + 1);
                v943 = (__int64)(v1162_26 - *((_QWORD *)&v1150[1] + 1)) >> 1;
                if ( v943 <= v941 + 1 )
                  v943 = v941 + 1;
                if ( v942 >= 0x7FFFFFFFFFFFFFFCLL )
                  v944 = 0x3FFFFFFFFFFFFFFFLL;
                else
                  v944 = v943;
                if ( v944 )
                {
                  if ( v944 >> 62 )
                    goto LABEL_1050;
                  v1142_1 = sub_C83A84(4 * v944);
                  v945 = (_DWORD *)(v1142_1 + 4 * v941);
                  v946 = (char *)v1162_21 - v1162_1;
                  *v945 = v902;
                  v1151_2 = v945 + 1;
                  if ( v1162_21 != (_DWORD *)v1162_1 )
                  {
LABEL_882:
                    n0x9C_5 = (unsigned __int64)(v946 - 4);
                    if ( n0x9C_5 < 0x9C
                      || (v992 = ((unsigned __int64)v1162_21 - v1162_1 - 4) & 0xFFFFFFFFFFFFFFFCLL,
                          &v940[v1142_1 - 4 - v992] > &v940[v1142_1 - 4])
                      || (_DWORD *)((char *)v1162_21 - v992 - 4) > v1162_21 - 1
                      || (unsigned __int64)((char *)v1162_21 - v1142_1 - v940) < 0x20 )
                    {
                      v1162_20 = v1162_21;
                      v949 = v945;
                    }
                    else
                    {
                      v993 = (long double *)(v1162_21 - 4);
                      v994 = (n0x9C_5 >> 2) + 1;
                      v995 = 4 * (v994 & 0x7FFFFFFFFFFFFFF8LL);
                      v996 = v994 & 0x7FFFFFFFFFFFFFF8LL;
                      v1162_20 = &v1162_21[v995 / 0xFFFFFFFFFFFFFFFCLL];
                      v949 = &v945[v995 / 0xFFFFFFFFFFFFFFFCLL];
                      v997 = v945 - 4;
                      do
                      {
                        v998 = *((_OWORD *)v993 - 1);
                        v1096_2 = *v993;
                        v996 -= 8LL;
                        v993 -= 2;
                        *(v997 - 1) = v998;
                        *v997 = *(_OWORD *)&v1096_2;
                        v997 -= 2;
                      }
                      while ( v996 );
                      if ( v994 == (v994 & 0x7FFFFFFFFFFFFFF8LL) )
                      {
LABEL_885:
                        *((_QWORD *)&v1150[1] + 1) = v949;
                        *(_QWORD *)&v1151 = v1151_2;
                        *((_QWORD *)&v1151 + 1) = v1142_1 + 4 * v944;
                        if ( !v1162_1 )
                        {
LABEL_791:
                          ++v874;
                          *(_QWORD *)&v1151 = v1151_2;
                          if ( v874 == (_DWORD)v1104 - 1 )
                            goto LABEL_787;
                          continue;
                        }
LABEL_904:
                        v1142_1 = sub_C83B3C(v1162_1, v942);
                        goto LABEL_791;
                      }
                    }
                    do
                    {
                      v950 = *--v1162_20;
                      *--v949 = v950;
                    }
                    while ( v1162_20 != (_DWORD *)v1162_1 );
                    goto LABEL_885;
                  }
                }
                else
                {
                  v1142_1 = 0LL;
                  v945 = (_DWORD *)(4 * v941);
                  v946 = (char *)v1162_21 - *((_QWORD *)&v1150[1] + 1);
                  v956 = (_DWORD *)(4 * v941);
                  *v956 = v902;
                  v1151_2 = v956 + 1;
                  if ( v1162_21 != (_DWORD *)v1162_1 )
                    goto LABEL_882;
                }
                break;
              }
              *((_QWORD *)&v1150[1] + 1) = v945;
              *(_QWORD *)&v1151 = v1151_2;
              *((_QWORD *)&v1151 + 1) = v1142_1 + 4 * v944;
              if ( !v1162_1 )
                goto LABEL_791;
              goto LABEL_904;
            }
LABEL_955:
            v1152[0] = *((_BYTE *)v1102 + 468);
            *(_OWORD *)&v1152[4] = *((_OWORD *)v1102 + 5);
            v1001 = *((_OWORD *)v1102 + 6);
            *(_OWORD *)&v1152[40] = v1127;
            *(_OWORD *)&v1152[20] = v1001;
            v1002 = *((_QWORD *)v1102 + 20);
            *(_DWORD *)&v1153[24] = 6;
            v1155 = v1099.n64_u32[0];
            v1154 = v1100.n64_u32[0];
            v1156 = v1101.n64_u32[0];
            *(_QWORD *)v1153 = v1002;
            v1157 = v1097;
            v1158 = v1095.n64_u32[0];
            v1159 = v1098.n64_u32[0];
            v1160 = LODWORD(v1096);
            v1003 = sub_48BC0C(v1150);
            v212 = *((_QWORD *)&v1145 + 1);
            v1161 = v1003;
            if ( *((_QWORD *)&v1145 + 1) < v1146 )
            {
LABEL_956:
              sub_47B7CC(*((_QWORD *)&v1145 + 1), v1150);
              v836 = v212 + 168;
LABEL_957:
              *((_QWORD *)&v1145 + 1) = v836;
              if ( *((_QWORD *)&v1150[1] + 1) )
              {
                v999 = *((_QWORD *)&v1150[1] + 1);
                *(_QWORD *)&v1151 = *((_QWORD *)&v1150[1] + 1);
                v1000 = *((_QWORD *)&v1151 + 1) - *((_QWORD *)&v1150[1] + 1);
LABEL_959:
                sub_C83B3C(v999, v1000);
              }
              goto LABEL_960;
            }
LABEL_756:
            v836 = sub_4E5090(&v1145, v1150);
            goto LABEL_957;
          }
        }
      }
      v1161 = 0LL;
      v1152[0] = 0;
      memset(v1150, 0, sizeof(v1150));
      v1151 = 0u;
      memset(&v1152[2], 0, 34);
      *(_OWORD *)&v1152[40] = 0u;
      memset(v1153, 0, sizeof(v1153));
      v1068_1 = v1102_1[118];
      v493 = *((_QWORD *)v1102_1 + 101);
      v494 = *((_QWORD *)v1102_1 + 100);
      v1066 = *((float *)v1102_1 + 118);
      v495 = (v493 - v494) >> 2;
      v1064 = *((float *)v1102_1 + 119);
      n3_1 = 0xAAAAAAAAAAAAAAABLL * v495;
      v1063 = *((float *)v1102_1 + 120);
      LODWORD(v1068_1) = v1102_1[121];
      v1083.n64_u64[0] = v1068_1;
      LODWORD(v1068_1) = v1102_1[122];
      v1071.n64_u64[0] = v1068_1;
      LODWORD(v1068_1) = v1102_1[123];
      v1077.n64_u64[0] = v1068_1;
      LODWORD(v1068_1) = v1102_1[124];
      v1068 = v1068_1;
      if ( v493 != v494 )
        sub_52C92C(v1150, 0xAAAAAAAAAAAAAAABLL * v495);
      v497.n64_u32[1] = HIDWORD(v1097);
      v498.n64_u32[1] = HIDWORD(v1068);
      if ( v493 != v494 )
      {
        v499 = -v1077.n64_f32[0];
        v500 = -v1083.n64_f32[0];
        v501 = -v1071.n64_f32[0];
        v502 = *(_QWORD *)&v1150[0];
        v503 = -v1101.n64_f32[0];
        v504 = -v1100.n64_f32[0];
        v498.n64_f32[0] = (float)(*(float *)&v1068 * *(float *)&v1068) + -0.5;
        v497.n64_f32[0] = (float)(*(float *)&v1097 * *(float *)&v1097) + -0.5;
        v505 = -v1099.n64_f32[0];
        v506 = *((_QWORD *)v1102 + 100);
        if ( n3_1 <= 1 )
          n3_6 = 1LL;
        else
          n3_6 = n3_1;
        if ( n3_1 <= 3 )
        {
          n3_2 = 0LL;
          goto LABEL_424;
        }
        v838 = v506 + 12 * n3_6;
        v839 = *(_QWORD *)&v1150[0] + 12 * n3_6;
        v841 = *(_QWORD *)&v1150[0] + 4LL < v838 - 4 && v506 + 4 < v839 - 4;
        v842 = v839 - 8;
        v843 = *(_QWORD *)&v1150[0] + 8LL >= v838 || v506 + 8 >= v839;
        v844 = v838 - 8;
        v845 = !v843;
        v846 = v506 >= v842 || *(_QWORD *)&v1150[0] >= v844;
        n3_2 = 0LL;
        if ( !v846 || v841 )
        {
LABEL_424:
          v509 = v1095.n64_f32[0];
          v510 = *(float *)&v1096;
          v511 = v1099.n64_f32[0];
          v512 = *(float *)&v1097;
          v513 = v1098.n64_f32[0];
          v1063_1 = v1063;
          v516 = v1100.n64_f32[0];
          v515 = v1101.n64_f32[0];
          v1064_1 = v1064;
          v1066_1 = v1066;
          v520 = v1077.n64_f32[0];
          v519 = v1083.n64_f32[0];
          v522 = *(float *)&v1068;
          v521 = v1071.n64_f32[0];
        }
        else
        {
          v509 = v1095.n64_f32[0];
          v510 = *(float *)&v1096;
          v511 = v1099.n64_f32[0];
          v512 = *(float *)&v1097;
          v513 = v1098.n64_f32[0];
          v1063_1 = v1063;
          v516 = v1100.n64_f32[0];
          v515 = v1101.n64_f32[0];
          v1064_1 = v1064;
          v1066_1 = v1066;
          v520 = v1077.n64_f32[0];
          v519 = v1083.n64_f32[0];
          v522 = *(float *)&v1068;
          v521 = v1071.n64_f32[0];
          if ( (v845 & 1) == 0 )
          {
            v847 = vdupq_lane_s32(v1071, 0);
            v848 = vdupq_lane_s32(v1083, 0);
            n3_2 = n3_6 & 0xFFFFFFFFFFFFFFFCLL;
            v849 = vdupq_lane_s32(v1077, 0);
            v850 = vdupq_lane_s32(v498, 0);
            v851 = n3_6 & 0xFFFFFFFFFFFFFFFCLL;
            v852 = vdupq_lane_s32(v1099, 0);
            v853 = vdupq_lane_s32(v1100, 0);
            v854 = (const float *)*((_QWORD *)v1102 + 100);
            v855 = vdupq_lane_s32(v1101, 0);
            v856 = vdupq_lane_s32(v497, 0);
            v857 = *(float **)&v1150[0];
            v858 = vdupq_lane_s32(v1095, 0);
            v859 = vdupq_lane_s32(v1098, 0);
            v860 = vdupq_lane_s32(*(int32x2_t *)&v1096, 0);
            do
            {
              v1202 = vld3q_f32(v854);
              v854 += 12;
              v851 -= 4LL;
              v861 = vaddq_f32(v1202.val[0], v1202.val[0]);
              v862 = vaddq_f32(v1202.val[1], v1202.val[1]);
              v1202.val[0] = vaddq_f32(v1202.val[2], v1202.val[2]);
              v863 = vmlaq_f32(vmlaq_f32(vmulq_n_f32(v862, v1071.n64_f32[0]), v861, v848), v1202.val[0], v849);
              v1202.val[2] = vmlaq_f32(
                               vmlaq_f32(
                                 vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v862, v499), v1202.val[0], v847), *(float *)&v1068),
                                 v850,
                                 v861),
                               v863,
                               v848);
              v864 = vmlaq_f32(
                       vmlaq_f32(
                         vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1202.val[0], v500), v861, v849), *(float *)&v1068),
                         v850,
                         v862),
                       v863,
                       v847);
              v1202.val[0] = vmulq_n_f32(
                               vmlaq_f32(
                                 vmlaq_f32(
                                   vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v861, v501), v862, v848), *(float *)&v1068),
                                   v850,
                                   v1202.val[0]),
                                 v863,
                                 v849),
                               v1063);
              v1202.val[1] = vmulq_n_f32(v1202.val[2], v1066);
              v1202.val[2] = vmulq_n_f32(v864, v1064);
              v1202.val[0] = vaddq_f32(v1202.val[0], v1202.val[0]);
              v1202.val[1] = vaddq_f32(v1202.val[1], v1202.val[1]);
              v1202.val[2] = vaddq_f32(v1202.val[2], v1202.val[2]);
              v865 = vmlaq_f32(
                       vmlaq_f32(vmulq_n_f32(v1202.val[2], v1071.n64_f32[0]), v1202.val[1], v848),
                       v1202.val[0],
                       v849);
              v866 = vmlaq_f32(
                       vmlaq_f32(
                         vmulq_n_f32(
                           vnegq_f32(vmlaq_f32(vmulq_n_f32(v1202.val[0], v500), v1202.val[1], v849)),
                           *(float *)&v1068),
                         v850,
                         v1202.val[2]),
                       v865,
                       v847);
              v867 = vmlaq_f32(
                       vmlaq_f32(
                         vmulq_n_f32(
                           vnegq_f32(vmlaq_f32(vmulq_n_f32(v1202.val[1], v501), v1202.val[2], v848)),
                           *(float *)&v1068),
                         v850,
                         v1202.val[0]),
                       v865,
                       v849);
              v868 = vmlaq_f32(
                       vmlaq_f32(
                         vmulq_n_f32(
                           vnegq_f32(vmlaq_f32(vmulq_n_f32(v1202.val[2], v499), v1202.val[0], v847)),
                           *(float *)&v1068),
                         v850,
                         v1202.val[1]),
                       v865,
                       v848);
              v1202.val[0] = vaddq_f32(v866, v866);
              v1202.val[1] = vaddq_f32(v867, v867);
              v1202.val[2] = vaddq_f32(v868, v868);
              v869 = vmlaq_f32(
                       vmlaq_f32(vmulq_n_f32(v1202.val[0], v1099.n64_f32[0]), v1202.val[2], v853),
                       v1202.val[1],
                       v855);
              v870 = vmlaq_f32(
                       vmlaq_f32(
                         vmulq_n_f32(
                           vmlaq_f32(vmulq_n_f32(v1202.val[1], -v1100.n64_f32[0]), v1202.val[2], v855),
                           *(float *)&v1097),
                         v856,
                         v1202.val[0]),
                       v869,
                       v852);
              v871 = vmlaq_f32(
                       vmlaq_f32(
                         vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1202.val[2], v505), v1202.val[0], v853), *(float *)&v1097),
                         v856,
                         v1202.val[1]),
                       v869,
                       v855);
              v1202.val[0] = vaddq_f32(
                               v858,
                               vmlaq_f32(
                                 vmlaq_f32(
                                   vmulq_n_f32(
                                     vmlaq_f32(vmulq_n_f32(v1202.val[0], -v1101.n64_f32[0]), v1202.val[1], v852),
                                     *(float *)&v1097),
                                   v856,
                                   v1202.val[2]),
                                 v869,
                                 v853));
              v1202.val[1] = vaddq_f32(v859, v870);
              v1202.val[2] = vaddq_f32(v860, v871);
              vst3q_f32(v857, v1202);
              v857 += 12;
            }
            while ( v851 );
            v509 = v1095.n64_f32[0];
            v510 = *(float *)&v1096;
            v516 = v1100.n64_f32[0];
            v515 = v1101.n64_f32[0];
            v513 = v1098.n64_f32[0];
            v520 = v1077.n64_f32[0];
            v519 = v1083.n64_f32[0];
            v503 = -v1101.n64_f32[0];
            v504 = -v1100.n64_f32[0];
            if ( n3_1 == n3_2 )
              goto LABEL_427;
          }
        }
        v523 = v502 + 12 * n3_2;
        v524 = n3_6 - n3_2;
        v525 = (float *)(v506 + 12 * n3_2 + 8);
        v526 = (float *)(v523 + 8);
        do
        {
          v527 = *(v525 - 2);
          v528 = *(v525 - 1);
          --v524;
          v529 = *v525;
          v525 += 3;
          v530 = v527 + v527;
          v531 = v528 + v528;
          v532 = v522 * (float)((float)((float)(v529 + v529) * v500) + (float)(v520 * v530));
          v533 = (float)((float)(v521 * v531) + (float)(v519 * v530)) + (float)(v520 * (float)(v529 + v529));
          v534 = (float)(v522 * (float)((float)(v530 * v501) + (float)(v519 * v531)))
               + (float)((float)(v529 + v529) * v498.n64_f32[0]);
          v535 = (float)(v522 * (float)((float)(v531 * v499) + (float)(v521 * (float)(v529 + v529))))
               + (float)(v530 * v498.n64_f32[0]);
          v536 = v1064_1 * (float)((float)(v532 + (float)(v531 * v498.n64_f32[0])) + (float)(v521 * v533));
          v537 = (float)(v1063_1 * (float)(v534 + (float)(v520 * v533)))
               + (float)(v1063_1 * (float)(v534 + (float)(v520 * v533)));
          v538 = (float)(v1066_1 * (float)(v535 + (float)(v519 * v533)))
               + (float)(v1066_1 * (float)(v535 + (float)(v519 * v533)));
          v539 = v536 + v536;
          v540 = -(float)((float)((float)(v538 * v501) + (float)(v519 * v539)) * v522);
          v541 = -(float)((float)((float)(v539 * v499) + (float)(v521 * v537)) * v522);
          v542 = (float)((float)(v521 * v539) + (float)(v519 * v538)) + (float)(v520 * v537);
          v543 = (float)(v539 * v498.n64_f32[0]) - (float)((float)((float)(v537 * v500) + (float)(v520 * v538)) * v522);
          v544 = (float)(v543 + (float)(v521 * v542)) + (float)(v543 + (float)(v521 * v542));
          v545 = (float)((float)(v540 + (float)(v537 * v498.n64_f32[0])) + (float)(v520 * v542))
               + (float)((float)(v540 + (float)(v537 * v498.n64_f32[0])) + (float)(v520 * v542));
          v546 = (float)((float)(v541 + (float)(v538 * v498.n64_f32[0])) + (float)(v519 * v542))
               + (float)((float)(v541 + (float)(v538 * v498.n64_f32[0])) + (float)(v519 * v542));
          v547 = (float)((float)(v511 * v544) + (float)(v516 * v546)) + (float)(v515 * v545);
          *(v526 - 2) = v509
                      + (float)((float)((float)(v512 * (float)((float)(v544 * v503) + (float)(v511 * v545)))
                                      + (float)(v546 * v497.n64_f32[0]))
                              + (float)(v516 * v547));
          *(v526 - 1) = v513
                      + (float)((float)((float)(v512 * (float)((float)(v545 * v504) + (float)(v515 * v546)))
                                      + (float)(v544 * v497.n64_f32[0]))
                              + (float)(v511 * v547));
          *v526 = v510
                + (float)((float)((float)(v512 * (float)((float)(v546 * v505) + (float)(v516 * v544)))
                                + (float)(v545 * v497.n64_f32[0]))
                        + (float)(v515 * v547));
          v526 += 3;
        }
        while ( v524 );
      }
LABEL_427:
      if ( (unsigned int *)((char *)&v1150[1] + 8) != v1102 + 164 )
        sub_4E4F2C((char *)&v1150[1] + 8);
      v1152[0] = *((_BYTE *)v1102 + 468);
      *(_WORD *)&v1152[2] = *((_WORD *)v1102 + 73);
      *(_OWORD *)&v1152[4] = *((_OWORD *)v1102 + 5);
      v548 = *((_OWORD *)v1102 + 6);
      *(_OWORD *)&v1152[40] = v1127;
      *(_DWORD *)&v1153[24] = 5;
      *(_OWORD *)&v1152[20] = v548;
      v1155 = v1099.n64_u32[0];
      v1154 = v1100.n64_u32[0];
      v1156 = v1101.n64_u32[0];
      v1160 = LODWORD(v1096);
      v1157 = v1097;
      v1158 = v1095.n64_u32[0];
      v1159 = v1098.n64_u32[0];
      v1161_3 = sub_48BC0C(v1150);
      v1142_1 = *(_QWORD *)&v1150[0];
      v1161 = v1161_3;
      n482 = 0xAAAAAAAAAAAAAAABLL * ((__int64)(*((_QWORD *)&v1150[0] + 1) - *(_QWORD *)&v1150[0]) >> 2);
      if ( n482 == 258 )
      {
        v551 = *((_QWORD *)&v1150[1] + 1);
        if ( (_QWORD)v1151 - *((_QWORD *)&v1150[1] + 1) == 6144LL )
          goto LABEL_432;
      }
      else if ( n482 == 482 )
      {
        v551 = *((_QWORD *)&v1150[1] + 1);
        if ( (_QWORD)v1151 - *((_QWORD *)&v1150[1] + 1) == 11520LL )
        {
LABEL_432:
          if ( v551 )
          {
            *(_QWORD *)&v1151 = v551;
            sub_C83B3C(v551, *((_QWORD *)&v1151 + 1) - v551);
            v1142_1 = *(_QWORD *)&v1150[0];
          }
          if ( !v1142_1 )
            goto LABEL_125;
LABEL_124:
          *((_QWORD *)&v1150[0] + 1) = v1142_1;
          v1142_1 = sub_C83B3C(v1142_1, *(_QWORD *)&v1150[1] - v1142_1);
          goto LABEL_125;
        }
      }
      v212 = *((_QWORD *)&v1145 + 1);
      if ( *((_QWORD *)&v1145 + 1) < v1146 )
        goto LABEL_956;
      goto LABEL_756;
    }
    *(_OWORD *)&v315 = 0uLL;
    v1070_1 = *((float *)v1102_1 + 118);
    v1106_1 = *((float *)v1102_1 + 119);
    v1087_1 = *((float *)v1102_1 + 120);
    LODWORD(v1097_1) = v1102_1[121];
    LODWORD(v14) = v1102_1[122];
    LODWORD(v15) = v1102_1[123];
    v1065_1 = *((float *)v1102_1 + 124);
    v1161 = 0LL;
    memset(v1150, 0, sizeof(v1150));
    v1151 = 0u;
    v1152[0] = 0;
    memset(&v1152[2], 0, 34);
    *(_OWORD *)&v1152[40] = 0u;
    memset(v1153, 0, sizeof(v1153));
    if ( v1150 != (_OWORD *)(v1102_1 + 200) )
    {
      v1065 = v1065_1;
      v1067.n64_u64[0] = v14;
      v1070 = v1070_1;
      v1076.n64_u64[0] = v15;
      v1082.n64_u64[0] = v1097_1;
      v1087 = v1087_1;
      v1106 = v1106_1;
      v1142_1 = sub_4E4A28(v1150);
      v320 = *(_QWORD *)&v1150[0];
      v321.n64_u32[1] = HIDWORD(v1097);
      v1106_2 = v1106;
      v323 = v1076.n64_f32[0];
      v325 = v1082.n64_f32[0];
      v1087_2 = v1087;
      if ( *((_QWORD *)&v1150[0] + 1) != *(_QWORD *)&v1150[0] )
      {
        v326 = (__int64)(*((_QWORD *)&v1150[0] + 1) - *(_QWORD *)&v1150[0]) >> 2;
        v327 = -v1076.n64_f32[0];
        v328 = -v1082.n64_f32[0];
        v329 = -v1067.n64_f32[0];
        v330 = -v1101.n64_f32[0];
        n3_3 = 0xAAAAAAAAAAAAAAABLL * v326;
        v332 = -v1100.n64_f32[0];
        v333 = -v1099.n64_f32[0];
        *(float *)&v315 = (float)(v1065 * v1065) + -0.5;
        v321.n64_f32[0] = (float)(*(float *)&v1097 * *(float *)&v1097) + -0.5;
        if ( 0xAAAAAAAAAAAAAAABLL * v326 <= 1 )
          v334 = 1LL;
        else
          v334 = 0xAAAAAAAAAAAAAAABLL * v326;
        if ( n3_3 <= 3 )
        {
          n3_4 = 0LL;
          goto LABEL_265;
        }
        v1004 = 12 * (v334 - 1);
        v1005 = !is_mul_ok(v334 - 1, 0xCuLL);
        n3_4 = 0LL;
        if ( (unsigned __int64)(*(_QWORD *)&v1150[0] + v1004) < *(_QWORD *)&v1150[0]
          || v1005
          || *(_QWORD *)&v1150[0] + 4LL + v1004 < (unsigned __int64)(*(_QWORD *)&v1150[0] + 4LL)
          || v1005
          || *(_QWORD *)&v1150[0] + 8LL + v1004 < (unsigned __int64)(*(_QWORD *)&v1150[0] + 8LL) )
        {
LABEL_265:
          v336 = v1095.n64_f32[0];
          v337 = *(float *)&v1096;
          v338 = v1099.n64_f32[0];
          v339 = *(float *)&v1097;
          v340 = v1098.n64_f32[0];
          v342 = v1100.n64_f32[0];
          v341 = v1101.n64_f32[0];
        }
        else
        {
          v336 = v1095.n64_f32[0];
          v337 = *(float *)&v1096;
          v338 = v1099.n64_f32[0];
          v339 = *(float *)&v1097;
          v340 = v1098.n64_f32[0];
          v342 = v1100.n64_f32[0];
          v341 = v1101.n64_f32[0];
          if ( !v1005 )
          {
            v1006 = vdupq_lane_s32(v1067, 0);
            v1007 = vdupq_lane_s32(v1082, 0);
            n3_4 = v334 & 0xFFFFFFFFFFFFFFFCLL;
            v1008 = vdupq_lane_s32(v1076, 0);
            v1009 = vdupq_lane_s32(*(int32x2_t *)&v315, 0);
            v1010 = v334 & 0xFFFFFFFFFFFFFFFCLL;
            v1011 = vdupq_lane_s32(v1099, 0);
            v1012 = vdupq_lane_s32(v1100, 0);
            v1013 = *(float **)&v1150[0];
            v1014 = vdupq_lane_s32(v1101, 0);
            v1015 = vdupq_lane_s32(v321, 0);
            v1016 = vdupq_lane_s32(v1095, 0);
            v1017 = vdupq_lane_s32(v1098, 0);
            v1018 = vdupq_lane_s32(*(int32x2_t *)&v1096, 0);
            do
            {
              v1203 = vld3q_f32(v1013);
              v1010 -= 4LL;
              v1019 = vaddq_f32(v1203.val[0], v1203.val[0]);
              v1020 = vaddq_f32(v1203.val[1], v1203.val[1]);
              v1203.val[0] = vaddq_f32(v1203.val[2], v1203.val[2]);
              v1021 = vmlaq_f32(vmlaq_f32(vmulq_n_f32(v1020, v1067.n64_f32[0]), v1019, v1007), v1203.val[0], v1008);
              v1203.val[2] = vmlaq_f32(
                               vmlaq_f32(
                                 vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1020, v327), v1203.val[0], v1006), v1065),
                                 v1009,
                                 v1019),
                               v1021,
                               v1007);
              v1022 = vmlaq_f32(
                        vmlaq_f32(
                          vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1203.val[0], v328), v1019, v1008), v1065),
                          v1009,
                          v1020),
                        v1021,
                        v1006);
              v1203.val[0] = vmulq_n_f32(
                               vmlaq_f32(
                                 vmlaq_f32(
                                   vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1019, v329), v1020, v1007), v1065),
                                   v1009,
                                   v1203.val[0]),
                                 v1021,
                                 v1008),
                               v1087);
              v1203.val[1] = vmulq_n_f32(v1203.val[2], v1070);
              v1203.val[2] = vmulq_n_f32(v1022, v1106);
              v1203.val[0] = vaddq_f32(v1203.val[0], v1203.val[0]);
              v1203.val[1] = vaddq_f32(v1203.val[1], v1203.val[1]);
              v1203.val[2] = vaddq_f32(v1203.val[2], v1203.val[2]);
              v1023 = vmlaq_f32(
                        vmlaq_f32(vmulq_n_f32(v1203.val[2], v1067.n64_f32[0]), v1203.val[1], v1007),
                        v1203.val[0],
                        v1008);
              v1024 = vmlaq_f32(
                        vmlaq_f32(
                          vmulq_n_f32(vnegq_f32(vmlaq_f32(vmulq_n_f32(v1203.val[0], v328), v1203.val[1], v1008)), v1065),
                          v1009,
                          v1203.val[2]),
                        v1023,
                        v1006);
              v1025 = vmlaq_f32(
                        vmlaq_f32(
                          vmulq_n_f32(vnegq_f32(vmlaq_f32(vmulq_n_f32(v1203.val[1], v329), v1203.val[2], v1007)), v1065),
                          v1009,
                          v1203.val[0]),
                        v1023,
                        v1008);
              v1026 = vmlaq_f32(
                        vmlaq_f32(
                          vmulq_n_f32(vnegq_f32(vmlaq_f32(vmulq_n_f32(v1203.val[2], v327), v1203.val[0], v1006)), v1065),
                          v1009,
                          v1203.val[1]),
                        v1023,
                        v1007);
              v1203.val[0] = vaddq_f32(v1024, v1024);
              v1203.val[1] = vaddq_f32(v1025, v1025);
              v1203.val[2] = vaddq_f32(v1026, v1026);
              v1027 = vmlaq_f32(
                        vmlaq_f32(vmulq_n_f32(v1203.val[0], v1099.n64_f32[0]), v1203.val[2], v1012),
                        v1203.val[1],
                        v1014);
              v1028 = vmlaq_f32(
                        vmlaq_f32(
                          vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1203.val[1], v332), v1203.val[2], v1014), *(float *)&v1097),
                          v1015,
                          v1203.val[0]),
                        v1027,
                        v1011);
              v1029 = vmlaq_f32(
                        vmlaq_f32(
                          vmulq_n_f32(vmlaq_f32(vmulq_n_f32(v1203.val[2], v333), v1203.val[0], v1012), *(float *)&v1097),
                          v1015,
                          v1203.val[1]),
                        v1027,
                        v1014);
              v1203.val[0] = vaddq_f32(
                               v1016,
                               vmlaq_f32(
                                 vmlaq_f32(
                                   vmulq_n_f32(
                                     vmlaq_f32(vmulq_n_f32(v1203.val[0], v330), v1203.val[1], v1011),
                                     *(float *)&v1097),
                                   v1015,
                                   v1203.val[2]),
                                 v1027,
                                 v1012));
              v1203.val[1] = vaddq_f32(v1017, v1028);
              v1203.val[2] = vaddq_f32(v1018, v1029);
              vst3q_f32(v1013, v1203);
              v1013 += 12;
            }
            while ( v1010 );
            v336 = v1095.n64_f32[0];
            v337 = *(float *)&v1096;
            v342 = v1100.n64_f32[0];
            v341 = v1101.n64_f32[0];
            v340 = v1098.n64_f32[0];
            v325 = v1082.n64_f32[0];
            v1087_2 = v1087;
            v1106_2 = v1106;
            v323 = v1076.n64_f32[0];
            if ( n3_3 == n3_4 )
              goto LABEL_268;
          }
        }
        v343 = v320 + 12 * n3_4;
        v344 = v334 - n3_4;
        v345 = (float *)(v343 + 8);
        do
        {
          --v344;
          v346 = *(v345 - 2) + *(v345 - 2);
          v347 = *(v345 - 1) + *(v345 - 1);
          v348 = *v345 + *v345;
          v349 = v1065 * (float)((float)(v347 * v327) + (float)(v1067.n64_f32[0] * v348));
          v350 = v1065 * (float)((float)(v348 * v328) + (float)(v323 * v346));
          v351 = (float)((float)(v1067.n64_f32[0] * v347) + (float)(v325 * v346)) + (float)(v323 * v348);
          v352 = (float)(v1065 * (float)((float)(v346 * v329) + (float)(v325 * v347))) + (float)(v348 * *(float *)&v315);
          v353 = v1070 * (float)((float)(v349 + (float)(v346 * *(float *)&v315)) + (float)(v325 * v351));
          v354 = v1106_2 * (float)((float)(v350 + (float)(v347 * *(float *)&v315)) + (float)(v1067.n64_f32[0] * v351));
          v355 = (float)(v1087_2 * (float)(v352 + (float)(v323 * v351)))
               + (float)(v1087_2 * (float)(v352 + (float)(v323 * v351)));
          v356 = v353 + v353;
          v357 = v354 + v354;
          v358 = -(float)((float)((float)(v356 * v329) + (float)(v325 * v357)) * v1065);
          v359 = -(float)((float)((float)(v357 * v327) + (float)(v1067.n64_f32[0] * v355)) * v1065);
          v360 = (float)((float)(v1067.n64_f32[0] * v357) + (float)(v325 * v356)) + (float)(v323 * v355);
          v361 = (float)(v357 * *(float *)&v315) - (float)((float)((float)(v355 * v328) + (float)(v323 * v356)) * v1065);
          v362 = (float)(v361 + (float)(v1067.n64_f32[0] * v360)) + (float)(v361 + (float)(v1067.n64_f32[0] * v360));
          v363 = (float)((float)(v358 + (float)(v355 * *(float *)&v315)) + (float)(v323 * v360))
               + (float)((float)(v358 + (float)(v355 * *(float *)&v315)) + (float)(v323 * v360));
          v364 = (float)((float)(v359 + (float)(v356 * *(float *)&v315)) + (float)(v325 * v360))
               + (float)((float)(v359 + (float)(v356 * *(float *)&v315)) + (float)(v325 * v360));
          v365 = (float)((float)(v338 * v362) + (float)(v342 * v364)) + (float)(v341 * v363);
          *(v345 - 2) = v336
                      + (float)((float)((float)(v339 * (float)((float)(v362 * v330) + (float)(v338 * v363)))
                                      + (float)(v364 * v321.n64_f32[0]))
                              + (float)(v342 * v365));
          *(v345 - 1) = v340
                      + (float)((float)((float)(v339 * (float)((float)(v363 * v332) + (float)(v341 * v364)))
                                      + (float)(v362 * v321.n64_f32[0]))
                              + (float)(v338 * v365));
          *v345 = v337
                + (float)((float)((float)(v339 * (float)((float)(v364 * v333) + (float)(v342 * v362)))
                                + (float)(v363 * v321.n64_f32[0]))
                        + (float)(v341 * v365));
          v345 += 3;
        }
        while ( v344 );
      }
    }
LABEL_268:
    v1088_2 = *((_QWORD *)v1102 + 76);
    v1088_1 = *((_QWORD *)v1102 + 77);
    v1088 = v1088_1;
    while ( 1 )
    {
      if ( v1088_2 == v1088_1 )
      {
        v1152[0] = *((_BYTE *)v1102 + 468);
        *(_OWORD *)&v1152[4] = *((_OWORD *)v1102 + 5);
        v552 = *((_OWORD *)v1102 + 6);
        *(_OWORD *)&v1152[40] = v1127;
        *(_DWORD *)&v1153[24] = 4;
        *(_OWORD *)&v1152[20] = v552;
        v1155 = v1099.n64_u32[0];
        v1158 = v1095.n64_u32[0];
        v1156 = v1101.n64_u32[0];
        v1159 = v1098.n64_u32[0];
        v1154 = v1100.n64_u32[0];
        v1157 = v1097;
        v1160 = LODWORD(v1096);
        v1161_4 = sub_48BC0C(v1150);
        v212 = *((_QWORD *)&v1145 + 1);
        v1161 = v1161_4;
        if ( *((_QWORD *)&v1145 + 1) < v1146 )
          goto LABEL_956;
        goto LABEL_756;
      }
      n3_5 = *(unsigned __int8 *)(v1088_2 + 18);
      if ( n3_5 >= 3 )
      {
        v369 = *(unsigned __int16 *)(v1088_2 + 16);
        v370 = *((_QWORD *)v1102 + 80) - *((_QWORD *)v1102 + 79);
        if ( v370 > v369 && v369 + n3_5 <= v370 )
          break;
      }
LABEL_269:
      v1088_1 = v1088;
      v1088_2 += 20LL;
    }
    v371 = 0;
    v372 = 0;
    v1107 = v1088_2;
    while ( 2 )
    {
      v374 = *((_QWORD *)v1102 + 79);
      v375 = v371 + (unsigned int)*(unsigned __int16 *)(v1088_2 + 16);
      if ( *((_QWORD *)v1102 + 80) - v374 <= (unsigned __int64)(v375 + 2) )
        goto LABEL_269;
      v376 = *(unsigned __int8 *)(v374 + *(unsigned __int16 *)(v1088_2 + 16));
      v377 = *(unsigned __int8 *)(v374 + v375 + 2);
      v378 = *(unsigned __int8 *)(v374 + (unsigned int)v375 + 1);
      v379 = 0xAAAAAAAAAAAAAAABLL * ((__int64)(*((_QWORD *)v1102 + 101) - *((_QWORD *)v1102 + 100)) >> 2);
      if ( v379 <= v376 || v379 <= v378 || v379 <= v377 )
      {
LABEL_277:
        v371 = (unsigned __int16)++v372;
        if ( (unsigned __int8)n3_5 - 2 <= (unsigned __int16)v372 )
          goto LABEL_269;
        continue;
      }
      break;
    }
    v1162_27 = *((_QWORD *)&v1151 + 1);
    v1151_4 = v1151;
    if ( (unsigned __int64)v1151 < *((_QWORD *)&v1151 + 1) )
    {
      *(_DWORD *)v1151 = v376;
      v1162_25 = (_DWORD *)(v1151_4 + 4);
      goto LABEL_307;
    }
    v1162_1 = *((_QWORD *)&v1150[1] + 1);
    v385 = v1151 - *((_QWORD *)&v1150[1] + 1);
    v386 = (__int64)(v1151 - *((_QWORD *)&v1150[1] + 1)) >> 2;
    if ( (unsigned __int64)(v386 + 1) >> 62 )
      goto LABEL_1056;
    v387 = *((_QWORD *)&v1151 + 1) - *((_QWORD *)&v1150[1] + 1);
    v388 = (__int64)(*((_QWORD *)&v1151 + 1) - *((_QWORD *)&v1150[1] + 1)) >> 1;
    if ( v388 <= v386 + 1 )
      v388 = v386 + 1;
    if ( v387 >= 0x7FFFFFFFFFFFFFFCLL )
      v389 = 0x3FFFFFFFFFFFFFFFLL;
    else
      v389 = v388;
    if ( v389 )
    {
      if ( v389 >> 62 )
        goto LABEL_1058;
      v1142_1 = sub_C83A84(4 * v389);
      v390 = (_DWORD *)(v1142_1 + 4 * v386);
      v391 = v1151_4 - v1162_1;
      *v390 = v376;
      v1162_25 = v390 + 1;
      if ( v1151_4 != v1162_1 )
      {
LABEL_298:
        n0x1C = v391 - 4;
        if ( n0x1C < 0x1C )
          goto LABEL_303;
        if ( (unsigned __int64)(v1151_4 - v1142_1 - v385) < 0x20 )
          goto LABEL_303;
        v393 = (long double *)(v1151_4 - 16);
        v394 = (n0x1C >> 2) + 1;
        v395 = 4 * (v394 & 0x7FFFFFFFFFFFFFF8LL);
        v396 = v394 & 0x7FFFFFFFFFFFFFF8LL;
        v1151_5 = v1151_4 - v395;
        v398 = &v390[v395 / 0xFFFFFFFFFFFFFFFCLL];
        v399 = (long double *)(v390 - 4);
        do
        {
          v400 = *((_OWORD *)v393 - 1);
          v315 = *v393;
          v396 -= 8LL;
          v393 -= 2;
          *((_OWORD *)v399 - 1) = v400;
          *v399 = v315;
          v399 -= 2;
        }
        while ( v396 );
        v1151_4 = v1151_5;
        v390 = v398;
        if ( v394 != (v394 & 0x7FFFFFFFFFFFFFF8LL) )
        {
LABEL_303:
          v398 = v390;
          do
          {
            v401 = *(_DWORD *)(v1151_4 - 4);
            v1151_4 -= 4LL;
            *--v398 = v401;
          }
          while ( v1151_4 != v1162_1 );
        }
        v1162_27 = v1142_1 + 4 * v389;
        *((_QWORD *)&v1150[1] + 1) = v398;
        *(_QWORD *)&v1151 = v1162_25;
        *((_QWORD *)&v1151 + 1) = v1162_27;
        if ( v1162_1 )
        {
LABEL_306:
          v1142_1 = sub_C83B3C(v1162_1, v387);
          v1162_27 = *((_QWORD *)&v1151 + 1);
        }
LABEL_307:
        *(_QWORD *)&v1151 = v1162_25;
        if ( (unsigned __int64)v1162_25 < v1162_27 )
        {
          *v1162_25 = v378;
          v1162_24 = v1162_25 + 1;
          goto LABEL_324;
        }
        v1162_1 = *((_QWORD *)&v1150[1] + 1);
        v403 = (char *)v1162_25 - *((_QWORD *)&v1150[1] + 1);
        v404 = ((__int64)v1162_25 - *((_QWORD *)&v1150[1] + 1)) >> 2;
        if ( (unsigned __int64)(v404 + 1) >> 62 )
          goto LABEL_1056;
        v405 = v1162_27 - *((_QWORD *)&v1150[1] + 1);
        v406 = (__int64)(v1162_27 - *((_QWORD *)&v1150[1] + 1)) >> 1;
        if ( v406 <= v404 + 1 )
          v406 = v404 + 1;
        if ( v405 >= 0x7FFFFFFFFFFFFFFCLL )
          v407 = 0x3FFFFFFFFFFFFFFFLL;
        else
          v407 = v406;
        if ( v407 )
        {
          if ( v407 >> 62 )
            goto LABEL_1058;
          v1142_1 = sub_C83A84(4 * v407);
          v408 = (_DWORD *)(v1142_1 + 4 * v404);
          v409 = (char *)v1162_25 - v1162_1;
          *v408 = v378;
          v1162_24 = v408 + 1;
          if ( v1162_25 != (_DWORD *)v1162_1 )
          {
LABEL_318:
            n0x1C_1 = (unsigned __int64)(v409 - 4);
            if ( n0x1C_1 < 0x1C || (unsigned __int64)((char *)v1162_25 - v1142_1 - v403) < 0x20 )
            {
              v1162_22 = v1162_25;
              v412 = v408;
              goto LABEL_321;
            }
            v429 = (long double *)(v1162_25 - 4);
            v430 = (n0x1C_1 >> 2) + 1;
            v431 = 4 * (v430 & 0x7FFFFFFFFFFFFFF8LL);
            v432 = v430 & 0x7FFFFFFFFFFFFFF8LL;
            v1162_22 = &v1162_25[v431 / 0xFFFFFFFFFFFFFFFCLL];
            v412 = &v408[v431 / 0xFFFFFFFFFFFFFFFCLL];
            v433 = (long double *)(v408 - 4);
            do
            {
              v434 = *((_OWORD *)v429 - 1);
              v315 = *v429;
              v432 -= 8LL;
              v429 -= 2;
              *((_OWORD *)v433 - 1) = v434;
              *v433 = v315;
              v433 -= 2;
            }
            while ( v432 );
            if ( v430 != (v430 & 0x7FFFFFFFFFFFFFF8LL) )
            {
              do
              {
LABEL_321:
                v413 = *--v1162_22;
                *--v412 = v413;
              }
              while ( v1162_22 != (_DWORD *)v1162_1 );
            }
            v1162_27 = v1142_1 + 4 * v407;
            *((_QWORD *)&v1150[1] + 1) = v412;
            *(_QWORD *)&v1151 = v1162_24;
            *((_QWORD *)&v1151 + 1) = v1162_27;
            if ( v1162_1 )
            {
LABEL_323:
              v1142_1 = sub_C83B3C(v1162_1, v405);
              v1162_27 = *((_QWORD *)&v1151 + 1);
            }
LABEL_324:
            *(_QWORD *)&v1151 = v1162_24;
            if ( (unsigned __int64)v1162_24 < v1162_27 )
            {
              *v1162_24 = v377;
              v373 = v1162_24 + 1;
              goto LABEL_276;
            }
            v1162_1 = *((_QWORD *)&v1150[1] + 1);
            v414 = (char *)v1162_24 - *((_QWORD *)&v1150[1] + 1);
            v415 = ((__int64)v1162_24 - *((_QWORD *)&v1150[1] + 1)) >> 2;
            if ( (unsigned __int64)(v415 + 1) >> 62 )
              goto LABEL_1056;
            v416 = v1162_27 - *((_QWORD *)&v1150[1] + 1);
            v417 = (__int64)(v1162_27 - *((_QWORD *)&v1150[1] + 1)) >> 1;
            if ( v417 <= v415 + 1 )
              v417 = v415 + 1;
            if ( v416 >= 0x7FFFFFFFFFFFFFFCLL )
              v418 = 0x3FFFFFFFFFFFFFFFLL;
            else
              v418 = v417;
            if ( v418 )
            {
              if ( v418 >> 62 )
                goto LABEL_1058;
              v1142_1 = sub_C83A84(4 * v418);
              v419 = (_DWORD *)(v1142_1 + 4 * v415);
              v420 = (char *)v1162_24 - v1162_1;
              *v419 = v377;
              v373 = v419 + 1;
              if ( v1162_24 != (_DWORD *)v1162_1 )
              {
LABEL_334:
                n0x1C_2 = (unsigned __int64)(v420 - 4);
                if ( n0x1C_2 < 0x1C || (unsigned __int64)((char *)v1162_24 - v1142_1 - v414) < 0x20 )
                {
                  v1162_23 = v1162_24;
                  v423 = v419;
                  goto LABEL_337;
                }
                v435 = (long double *)(v1162_24 - 4);
                v436 = (n0x1C_2 >> 2) + 1;
                v437 = 4 * (v436 & 0x7FFFFFFFFFFFFFF8LL);
                v438 = v436 & 0x7FFFFFFFFFFFFFF8LL;
                v1162_23 = &v1162_24[v437 / 0xFFFFFFFFFFFFFFFCLL];
                v423 = &v419[v437 / 0xFFFFFFFFFFFFFFFCLL];
                v439 = (long double *)(v419 - 4);
                do
                {
                  v440 = *((_OWORD *)v435 - 1);
                  v315 = *v435;
                  v438 -= 8LL;
                  v435 -= 2;
                  *((_OWORD *)v439 - 1) = v440;
                  *v439 = v315;
                  v439 -= 2;
                }
                while ( v438 );
                if ( v436 != (v436 & 0x7FFFFFFFFFFFFFF8LL) )
                {
                  do
                  {
LABEL_337:
                    v424 = *--v1162_23;
                    *--v423 = v424;
                  }
                  while ( v1162_23 != (_DWORD *)v1162_1 );
                }
                *((_QWORD *)&v1150[1] + 1) = v423;
                *(_QWORD *)&v1151 = v373;
                *((_QWORD *)&v1151 + 1) = v1142_1 + 4 * v418;
                if ( !v1162_1 )
                {
LABEL_276:
                  v1088_2 = v1107;
                  *(_QWORD *)&v1151 = v373;
                  LOBYTE(n3_5) = *(_BYTE *)(v1107 + 18);
                  goto LABEL_277;
                }
LABEL_348:
                v1142_1 = sub_C83B3C(v1162_1, v416);
                goto LABEL_276;
              }
            }
            else
            {
              v1142_1 = 0LL;
              v419 = (_DWORD *)(4 * v415);
              v420 = (char *)v1162_24 - *((_QWORD *)&v1150[1] + 1);
              v428 = (_DWORD *)(4 * v415);
              *v428 = v377;
              v373 = v428 + 1;
              if ( v1162_24 != (_DWORD *)v1162_1 )
                goto LABEL_334;
            }
            *((_QWORD *)&v1150[1] + 1) = v419;
            *(_QWORD *)&v1151 = v373;
            *((_QWORD *)&v1151 + 1) = v1142_1 + 4 * v418;
            if ( !v1162_1 )
              goto LABEL_276;
            goto LABEL_348;
          }
        }
        else
        {
          v1142_1 = 0LL;
          v408 = (_DWORD *)(4 * v404);
          v409 = (char *)v1162_25 - *((_QWORD *)&v1150[1] + 1);
          v427 = (_DWORD *)(4 * v404);
          *v427 = v378;
          v1162_24 = v427 + 1;
          if ( v1162_25 != (_DWORD *)v1162_1 )
            goto LABEL_318;
        }
        v1162_27 = v1142_1 + 4 * v407;
        *((_QWORD *)&v1150[1] + 1) = v408;
        *(_QWORD *)&v1151 = v1162_24;
        *((_QWORD *)&v1151 + 1) = v1162_27;
        if ( v1162_1 )
          goto LABEL_323;
        goto LABEL_324;
      }
    }
    else
    {
      v1142_1 = 0LL;
      v390 = (_DWORD *)(4 * v386);
      v391 = v1151 - *((_QWORD *)&v1150[1] + 1);
      v425 = (_DWORD *)(4 * v386);
      *v425 = v376;
      v1162_25 = v425 + 1;
      if ( v1151_4 != v1162_1 )
        goto LABEL_298;
    }
    v426 = v390;
    v1162_27 = v1142_1 + 4 * v389;
    *((_QWORD *)&v1150[1] + 1) = v426;
    *(_QWORD *)&v1151 = v1162_25;
    *((_QWORD *)&v1151 + 1) = v1162_27;
    if ( v1162_1 )
      goto LABEL_306;
    goto LABEL_307;
  }
LABEL_972:
  v1030 = v1146;
  v1031 = v1130;
  v1146 = 0LL;
  *(_OWORD *)v1061 = v1145;
  *(_QWORD *)(v1061 + 16) = v1030;
  v1145 = 0uLL;
  if ( v1031 )
  {
    v1131 = v1031;
    sub_C83B3C(v1031, v1132 - v1031);
  }
  if ( v1133 )
  {
    v1134 = v1133;
    sub_C83B3C(v1133, v1135 - v1133);
  }
  if ( v1136 )
  {
    v1137 = v1136;
    sub_C83B3C(v1136, v1138 - v1136);
  }
  if ( v1139 )
  {
    v1140 = v1139;
    sub_C83B3C(v1139, v1141 - v1139);
  }
  v1142_1 = v1142;
  if ( v1142 )
  {
    v1143 = v1142;
    v1142_1 = sub_C83B3C(v1142, v1144 - v1142);
  }
  v1032 = v1145;
  if ( (_QWORD)v1145 )
  {
    v1033 = *((_QWORD *)&v1145 + 1);
    v1034 = v1145;
    if ( *((_QWORD *)&v1145 + 1) != (_QWORD)v1145 )
    {
      do
      {
        v1035 = *(_QWORD *)(v1033 - 144);
        if ( v1035 )
        {
          v1036 = *(_QWORD *)(v1033 - 128);
          *(_QWORD *)(v1033 - 136) = v1035;
          sub_C83B3C(v1035, v1036 - v1035);
        }
        v1037 = v1033 - 168;
        v1038 = *(_QWORD *)(v1033 - 168);
        if ( v1038 )
        {
          v1039 = *(_QWORD *)(v1033 - 152);
          *(_QWORD *)(v1033 - 160) = v1038;
          sub_C83B3C(v1038, v1039 - v1038);
        }
        v1033 -= 168LL;
      }
      while ( v1037 != v1032 );
      v1034 = v1145;
    }
    *((_QWORD *)&v1145 + 1) = v1032;
    v1142_1 = sub_C83B3C(v1034, v1146 - v1034);
  }
  v1040 = v1147;
  if ( v1147 )
  {
    v1041 = v1148;
    v1042 = v1147;
    if ( v1148 != v1147 )
    {
      do
      {
        v1041 -= 248;
        sub_52B114(v1041);
      }
      while ( v1041 != v1040 );
      v1042 = v1147;
    }
    v1148 = v1040;
    v1142_1 = sub_C83B3C(v1042, v1149 - (_QWORD)v1042);
  }
  if ( *(_QWORD *)(StatusReg + 40) != v1192 )
    goto LABEL_1092;
  return v1142_1;
}
