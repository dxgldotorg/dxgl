// DXGL
// Copyright (C) 2011-2026 William Feely

// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 2.1 of the License, or (at your option) any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.

// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA

#ifndef IDC_STATIC
#define IDC_STATIC (-1)
#endif

// Dialogs
#define IDD_DXGLCFG                             101
#define IDD_LOADING                             102
#define IDD_TEXSHADER                           103
#define IDD_VERTEXSHADER                        104
#define IDD_MODELIST                            105
#define IDD_SAVEINI                             106
#define IDD_WINDOWSTYLE                         107
#define IDD_CORES                               108

// Tabs
#define IDD_DISPLAY                             201
#define IDD_EFFECTS                             202
#define IDD_3DGRAPHICS                          203
#define IDD_ADVANCED                            204
#define IDD_DEBUG                               205
#define IDD_HACKS                               206
#define IDD_TRACING                             207
#define IDD_TESTGFX                             208
#define IDD_ABOUT                               209

// Icons
#define IDI_DXGL                                301
#define IDI_DXGLSM                              302
#define IDI_STAR                                303
#define IDI_X16                                 304

// Menus
#define IDM_TESTMENU                            400
#define IDM_FI_CLOSE                            410

// Controls - DXGL Config Dialog
#define IDC_APPLY                               1000
#define IDC_APPS                                1001
#define IDC_TABS                                1002
#define IDC_ADD                                 1003
#define IDC_REMOVE                              1004
#define IDC_RESTOREDEFAULTS                     1005

// Bitmaps
#define IDB_DXGLINV                             311
#define IDB_DXGLINV64                           312

// Controls - Progress Dialog
//#define IDC_PROGRESS                            1101

// Controls - Display Tab
#define IDC_VIDMODE                             2001
#define IDC_COLORDEPTH                          2002
#define IDC_SCALE                               2003
#define IDC_EXTRAMODES                          2004
#define IDC_ASPECT                              2005
#define IDC_SORTMODES                           2006
#define IDC_DPISCALE                            2007
#define IDC_VSYNC                               2008
#define IDC_FULLMODE                            2009
#define IDC_FIXEDSCALELABEL                     2010
#define IDC_FIXEDSCALELABELX                    2011
#define IDC_FIXEDSCALEX                         2012
#define IDC_FIXEDSCALELABELY                    2013
#define IDC_FIXEDSCALEY                         2014
#define IDC_CUSTOMMODELABEL                     2015
#define IDC_CUSTOMMODE                          2016
#define IDC_SETMODE                             2017
#define IDC_WINDOWSCALE                         2018
#define IDC_DARKMODE                            2019
#define IDC_WINDOWCORNER                        2020
#define IDC_COLOR                               2021
#define IDC_SINGLEBUFFER                        2022
#define IDC_SETDISPLAYCONFIG                    2023

// Controls - Effects Tab
#define IDC_POSTSCALE                           2101
#define IDC_POSTSCALESIZE                       2102
#define IDC_USESHADER                           2103
#define IDC_SHADER                              2104
#define IDC_BROWSESHADER                        2105
#define IDC_PRIMARYSCALE                        2106
#define IDC_BLTFILTER                           2107
#define IDC_CUSTOMSCALELABEL                    2108
#define IDC_CUSTOMSCALELABELX                   2109
#define IDC_CUSTOMSCALEX                        2110
#define IDC_CUSTOMSCALELABELY                   2111
#define IDC_CUSTOMSCALEY                        2112
#define IDC_BLTTHRESHOLDLABEL                   2113
#define IDC_BLTTHRESHOLDSLIDER                  2114
#define IDC_BLTTHRESHOLD                        2115
#define IDC_SHADEROPTIONSCAPTION                2116
#define IDC_SHADEROPTIONS                       2117

// Controls - 3D Graphics Tab
#define IDC_TEXFILTER                           2201
#define IDC_ANISO                               2202
#define IDC_MSAA                                2203
#define IDC_ASPECT3D                            2204
#define IDC_DITHERING                           2205
#define IDC_LIMITTEXFORMATS                     2206

// Controls - Advanced Tab
#define IDC_TEXTUREFORMAT                       2301
#define IDC_TEXUPLOAD                           2302
#define IDC_DISPLAYNAME                         2303
#define IDC_LOWCOLORRENDER                      2304
#define IDC_WINDOWPOS                           2305
#define IDC_REMEMBERWINDOWPOS                   2306
#define IDC_REMEMBERWINDOWSIZE                  2307
#define IDC_WINDOWX                             2308
#define IDC_WINDOWY                             2309
#define IDC_WINDOWWIDTH                         2310
#define IDC_WINDOWHEIGHT                        2311
#define IDC_WINDOWMAXIMIZED                     2312
#define IDC_NOAUTOSIZE                          2313
#define IDC_CAPTUREMOUSE                        2314
#define IDC_PATHLABEL                           2315
#define IDC_PROFILEPATH                         2316
#define IDC_COMREG                              2317
#define IDC_WRITEINI                            2318

// Controls - Debug Tab
#define IDC_DEBUGLIST                           2401
#define IDC_GLVERSION                           2402

// Controls - Hacks Tab
#define IDC_HACKSLIST                           2501
#define IDC_HACKSDROPDOWN                       2502
#define IDC_HACKSEDIT                           2503
#define IDC_HACKSBTNRESET                       2504
#define IDC_HACKSBTNEDIT                        2505


// Controls - Graphics Tests Tab
#define IDC_TESTLIST                            2601
#define IDC_VIDMODES                            2602
#define IDC_WINDOWED                            2603
#define IDC_FULLSCREEN                          2604
#define IDC_RESIZABLE                           2605
#define IDC_TESTVSYNC                           2606
#define IDC_SOFTD3D                             2607
#define IDC_APIVER                              2608
#define IDC_SPINAPI                             2609
#define IDC_BUFFERS                             2610
#define IDC_SPINBACK                            2611
#define IDC_FRAMERATE                           2612
#define IDC_SPINFRAME                           2613
#define IDC_FILTERLABEL                         2614
#define IDC_FILTER                              2615
#define IDC_FSAALABEL                           2616
#define IDC_FSAA                                2617
#define IDC_TEST                                2618
#define IDC_GRPSELECT                           2619
#define IDC_GRPRESOLUTION                       2620
#define IDC_GRPDISPLAYMODE                      2621

// Controls - About Tab
#define IDC_ABOUTTEXT                           2701
#define IDC_DDTYPE                              2702
#define IDC_DDVER                               2703
#define IDC_WINUIOPTIN                          2704
#define IDC_DXDIAG                              2705

// Controls - Shader Test Dialog Common
#define IDC_DISPLAY                             2801
#define IDC_TEXTURE                             2802
#define IDC_TEXTUREFILE                         2803
#define IDC_TEXTUREBROWSE                       2804
#define IDC_VERTEXFOGMODE                       2805
#define IDC_PIXELFOGMODE                        2806
#define IDC_FOGSTART                            2807
#define IDC_FOGEND                              2808
#define IDC_FOGDENSITY                          2809
#define IDC_RANGEBASEDFOG                       2810
#define IDC_FOGENABLE                           2811
#define IDC_DIFFUSE                             2812
#define IDC_DIFFUSESELECT                       2813
#define IDC_SPECULAR                            2814
#define IDC_SPECULARSELECT                      2815
#define IDC_FACTOR                              2816
#define IDC_FACTORSELECT                        2817
#define IDC_FOGCOLOR                            2818
#define IDC_FOGCOLORSELECT                      2819
#define IDC_BGCOLOR                             2820
#define IDC_BGCOLORSELECT                       2821


// Controls - Texture Shader Test Dialog
#define IDC_TEXSTAGE                            2901
#define IDC_SPINSTAGE                           2902
#define IDC_TEXCOLORKEY                         2903
#define IDC_SETTEXCOLORKEY                      2904
#define IDC_CARG1                               2905
#define IDC_CARG1INV                            2906
#define IDC_CARG1A                              2907
#define IDC_CARG2                               2908
#define IDC_CARG2INV                            2909
#define IDC_CARG2A                              2910
#define IDC_COLOROP                             2911
#define IDC_AARG1                               2912
#define IDC_AARG1INV                            2913
#define IDC_AARG1A                              2914
#define IDC_AARG2                               2915
#define IDC_AARG2INV                            2916
#define IDC_AARG2A                              2917
#define IDC_ALPHAOP                             2918
#define IDC_TEXTUREPREVIEW                      2919
#define IDC_ALPHABLEND                          2920
#define IDC_SRCBLEND                            2921
#define IDC_DESTBLEND                           2922
#define IDC_ALPHAREF                            2923
#define IDC_SPINALPHAREF                        2924
#define IDC_ALPHAFUNC                           2925
#define IDC_ALPHASTIPPLE                        2926
#define IDC_ALPHATEST                           2927
#define IDC_COLORKEY                            2928
#define IDC_COLORKEYBLEND                       2929
#define IDC_LINESTIPPLEPATTERN                  2930
#define IDC_LINESTIPPLEREPEAT                   2931
#define IDC_SPINLINEREPEAT                      2932
#define IDC_FILLSTIPPLELLLABEL                  2933
#define IDC_FILLSTIPPLETYPE                     2934
#define IDC_FILLSTIPPLEFILE                     2935
#define IDC_FILLSTIPPLEBROWSE                   2936
#define IDC_FILLSTIPPLEPREVIEW                  2937
#define IDC_GRPTEXSTAGE                         2938
#define IDC_GRPCOLORS                           2939
#define IDC_GRPALPHA                            2940
#define IDC_GRPFOG                              2941
#define IDC_GRPSTIPPLE                          2942

// Controls - Vertex Test Dialog
#define IDC_AMBIENT                             3001
#define IDC_AMBIENTSELECT                       3002
#define IDC_EMISSIVE                            3003
#define IDC_EMISSIVESELECT                      3004
#define IDC_MATAMBIENT                          3005
#define IDC_MATAMBIENTSELECT                    3006
#define IDC_MATDIFFUSE                          3007
#define IDC_MATDIFFUSESELECT                    3008
#define IDC_MATSPECULAR                         3009
#define IDC_MATSPECULARSELECT                   3010
#define IDC_FILLMODE                            3011
#define IDC_SHADEMODE                           3012
#define IDC_CULLMODE                            3013
#define IDC_ENABLELIGHT                         3014
#define IDC_ENABLESPECULAR                      3015
#define IDC_VERTEXCOLOR                         3016
#define IDC_LOCALVIEWER                         3017
#define IDC_DETAIL                              3018
#define IDC_SPINDETAIL                          3019
#define IDC_DIFFUSESOURCE                       3020
#define IDC_AMBIENTSOURCE                       3021
#define IDC_SPECULARSOURCE                      3022
#define IDC_EMISSIVESOURCE                      3023
#define IDC_LIGHTNUMBER                         3024
#define IDC_SPINLIGHT                           3025
#define IDC_LIGHTDIFFUSE                        3026
#define IDC_LIGHTDIFFUSESELECT                  3027
#define IDC_LIGHTAMBIENT                        3028
#define IDC_LIGHTAMBIENTSELECT                  3029
#define IDC_LIGHTTYPE                           3030
#define IDC_LIGHTSPECULAR                       3031
#define IDC_LIGHTSPECULARSELECT                 3032
#define IDC_LIGHTRANGE                          3033
#define IDC_LIGHTENABLED                        3034
#define IDC_POWER                               3035
#define IDC_LIGHTFALLOFF                        3036
#define IDC_LIGHTATTEN0                         3037
#define IDC_LIGHTATTEN1                         3038
#define IDC_LIGHTATTEN2                         3039
#define IDC_LIGHTTHETA                          3040
#define IDC_LIGHTPHI                            3041
#define IDC_GRPTEXTURE                          3042
#define IDC_GRPSETTINGS                         3043
#define IDC_GRPVERTEXCOLOR                      3044
#define IDC_GRPLIGHTS                           3045

// Controls - Window style test dialog
#define IDC_WSMAXIMIZEBOX                       3100
#define IDC_WSMINIMIZEBOX                       3101
#define IDC_WSTHICKFRAME                        3102
#define IDC_WSSYSMENU                           3103
#define IDC_WSHSCROLL                           3104
#define IDC_WSVSCROLL                           3105
#define IDC_WSDLGFRAME                          3106
#define IDC_WSBORDER                            3107
#define IDC_WSCAPTION                           3108
#define IDC_WSMAXIMIZE                          3109
#define IDC_WSCLIPCHILDREN                      3110
#define IDC_WSCLIPSIBLINGS                      3111
#define IDC_WSDISABLED                          3112
#define IDC_WSVISIBLE                           3113
#define IDC_WSMINIMIZE                          3114
#define IDC_WSCHILD                             3115
#define IDC_WSPOPUP                             3116
#define IDC_WSOVERLAPPEDWINDOW                  3117
#define IDC_WSPOPUPWINDOW                       3118
#define IDC_MENUBAR                             3119
#define IDC_BTNMINIMIZE                         3120
#define IDC_BTNMAXIMIZE                         3121
#define IDC_BTNRESTORE                          3122
#define IDC_BTNSHOW                             3123
#define IDC_BTNHIDE                             3124
#define IDC_BTNDISABLE                          3125
#define IDC_BTNENABLE                           3126
#define IDC_WSEXDLGMODALFRAME                   3127
#define IDC_WSEXNOPARENTNOTIFY                  3128
#define IDC_WSEXTOPMOST                         3129
#define IDC_WSEXACCEPTFILES                     3130
#define IDC_WSEXTRANSPARENT                     3131
#define IDC_WSEXMDICHILD                        3132
#define IDC_WSEXTOOLWINDOW                      3133
#define IDC_WSEXWINDOWEDGE                      3134
#define IDC_WSEXCLIENTEDGE                      3135
#define IDC_WSEXCONTEXTHELP                     3136
#define IDC_WSEXRIGHT                           3137
#define IDC_WSEXRTLREADING                      3138
#define IDC_WSEXLEFTSCROLLBAR                   3139
#define IDC_WSEXCONTROLPARENT                   3140
#define IDC_WSEXSTATICEDGE                      3141
#define IDC_WSEXAPPWINDOW                       3142
#define IDC_WSEXLAYERED                         3143
#define IDC_WSEXNOINHERITLAYOUT                 3144
#define IDC_WSEXNOREDIRECTIONBITMAP             3145
#define IDC_WSEXLAYOUTRTL                       3146
#define IDC_WSEXCOMPOSITED                      3147
#define IDC_WSEXNOACTIVATE                      3148
#define IDC_WSEXOVERLAPPEDWINDOW                3149
#define IDC_WSEXPALETTEWINDOW                   3150
#define IDC_WINDOWSTATUS                        3151
#define IDC_WINDOWRESIZEX                       3152
#define IDC_WINDOWRESIZEY                       3153
#define IDC_WINDOWMOVEX                         3154
#define IDC_WINDOWMOVEY                         3155
#define IDC_RESIZEWINDOW                        3156
#define IDC_RESIZECLIENT                        3157
#define IDC_MOVEWINDOW                          3158
#define IDC_MOVECLIENT                          3159
#define IDC_MOVESIZE                            3160
#define IDC_MOVESIZECLIENT                      3161
#define IDC_GRPSTYLE                            3162
#define IDC_GRPEXSTYLE                          3163

// Controls - Mode list dialog
#define IDC_MODELIST                            3201

// Controls - Save .ini file dialog
#define IDC_NOWRITEREGISTRY                     3301
#define IDC_OVERRIDEREGISTRY                    3302
#define IDC_NOOVERWRITE                         3303
#define IDC_SAVESHA256                          3304
#define IDC_NOUNINSTALL                         3305
#define IDC_GRPINIOPTIONS                       3306

// Controls - Tracing tab
#define IDC_TRACEX64NOTICE                      3401
#define IDC_TRACERESET                          3402
#define IDC_LOGSYSINFO                          3410
#define IDC_LOGERROR                            3411
#define IDC_LOGAPI                              3412
#define IDC_LOGAPIEXTENDED                      3413
#define IDC_LOGAPIRESULT                        3414
#define IDC_LOGSHADER                           3415
#define IDC_LOGMOUSEHOOK                        3420

// Controls - Affinity dialog
#define IDC_CPU0                                3500
#define IDC_CPU1                                3501
#define IDC_CPU2                                3502
#define IDC_CPU3                                3503
#define IDC_CPU4                                3504
#define IDC_CPU5                                3505
#define IDC_CPU6                                3506
#define IDC_CPU7                                3507
#define IDC_CPU8                                3508
#define IDC_CPU9                                3509
#define IDC_CPU10                               3510
#define IDC_CPU11                               3511
#define IDC_CPU12                               3512
#define IDC_CPU13                               3513
#define IDC_CPU14                               3514
#define IDC_CPU15                               3515
#define IDC_CPU16                               3516
#define IDC_CPU17                               3517
#define IDC_CPU18                               3518
#define IDC_CPU19                               3519
#define IDC_CPU20                               3520
#define IDC_CPU21                               3521
#define IDC_CPU22                               3522
#define IDC_CPU23                               3523
#define IDC_CPU24                               3524
#define IDC_CPU25                               3525
#define IDC_CPU26                               3526
#define IDC_CPU27                               3527
#define IDC_CPU28                               3528
#define IDC_CPU29                               3529
#define IDC_CPU30                               3530
#define IDC_CPU31                               3531
#define IDC_CPU32                               3532
#define IDC_CPU33                               3533
#define IDC_CPU34                               3534
#define IDC_CPU35                               3535
#define IDC_CPU36                               3536
#define IDC_CPU37                               3537
#define IDC_CPU38                               3538
#define IDC_CPU39                               3539
#define IDC_CPU40                               3540
#define IDC_CPU41                               3541
#define IDC_CPU42                               3542
#define IDC_CPU43                               3543
#define IDC_CPU44                               3544
#define IDC_CPU45                               3545
#define IDC_CPU46                               3546
#define IDC_CPU47                               3547
#define IDC_CPU48                               3548
#define IDC_CPU49                               3549
#define IDC_CPU50                               3550
#define IDC_CPU51                               3551
#define IDC_CPU52                               3552
#define IDC_CPU53                               3553
#define IDC_CPU54                               3554
#define IDC_CPU55                               3555
#define IDC_CPU56                               3556
#define IDC_CPU57                               3557
#define IDC_CPU58                               3558
#define IDC_CPU59                               3559
#define IDC_CPU60                               3560
#define IDC_CPU61                               3561
#define IDC_CPU62                               3562
#define IDC_CPU63                               3563
#define IDC_SINGLECORE                          3564
#define IDC_ALLCORES						    3565
#define IDC_SINGLEECORE                         3566
#define IDC_ALLPCORES                           3567
#define IDC_ALLECORES                           3568
#define IDC_COREDLGSPACER                       3569

