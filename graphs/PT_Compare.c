Protects:
    Clock = 3;
    STREAM_IN = 5;
    STREAM_OUT = 5;
    PDM_OUT = 1;
    MEM_OUT = 2;
    MEM_IN = 3;
    LIMITER = 1;
    RESAMPLER = 1;
    NORMSAT = 1;
    SPLITTER = 1;
    MIXER = 1;
    GFU = 1;
    
SFU_CreateGraph("protectedTransparencyG");
Defines:
    CIC_N = 8; CIC_M = 1; CIC_R = 8; CIC_Shift = 0;

Filters:
    PDM_INTERPOLATION_FILTER =
    {
        CRFB_INT,
        {
            5540, 70669, 458739, 2098672, 4665325, -8388608,
            -5540, -70669, -458739, -2098672, -4665325,
            -4248414, -1500259,
            -23, -23, -8, -8,
            67108864, -67108864
        }
    };

    ANTI_ALIASING_LOWPASS =
    {
        IIR_BQ_DF1,
        {
            4,
            {-1037110233, 2033280109, -1037091212, 2103152192, -1059717630, 27, -31, -30, 0},
            {-1047027615, 2033280109, -1040568315, 2070459709, -1022650394, 0, -31, -30, 0},
            {2033280109, -1577722271, 693344185, 2025940520, -968996077, -5, -31, -30, 0},
            {2033280109, 245349001, 288353343, 1990712858, -924567619, -6, -31, -30, 0},
            -28
        }
    };

    DMIC_HIGH_PASS =
    {
        IIR_DF1,
        {
            1, -31, -31, 0, 0, 0, 2147448510,
            {-2147448510, 2147413373},
        }
    };

    DUMMY_FILTER =
    {
        FIR, {1, 0, 1, {0}, 0}
    };

    FIR_DELAY_FILTER =
    {
        FIR, {10, 0, 0, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {1}, 0}
    };

     ANC_FEEDFORWARD_FILTER =
    {
        IIR_BQ_DF1,
        {
            8,
            {-383775173, 767405985, -383630873, 1073527073, -536656185, 29, -31, -29, 0},
            {-383874174, 767405985, -383532222, 1073228624, -536358697, 2, -31, -29, 0},
            {-386611366, 767405985, -380847854, 1071908933, -535039585, -1, -31, -29, 0},
            {-387550356, 767405985, -382029658, 1069928451, -533681836, 0, -31, -29, 0},
            {-427157627, 767405985, -345185342, 1069265717, -532541367, -3, -31, -29, 0},
            {394880701, 767405985, 372874222, -1538080478, -465156272, 0, -31, -30, 0},
            {-390807946, 767405985, -382324212, 881381712, -436106591, 8, -31, -29, 0},
            {-151812886, -620845739, 767405985, 507928588, -37488490, 8, -31, -31, 0},
            -27
        }
    };

    ANC_FEEDBACK_FILTER =
    {
        IIR_BQ_DF1,
        {
            8,
            {-426733816, 846547415, -421021989, 1062074992, -526455033, 29, -31, -29, 0},
            {-430720481, 846547415, -419469455, 984786061, -453682027, 2, -31, -29, 0},
            {846547415, -512411290, 81121294, 1293701119, -221395739, 3, -31, -31, 0},
            {-559254404, 846547415, -288635375, 1072605098, -535736170, -7, -31, -29, 0},
            {1693094830, 52400338, 473185, -1175334275, -160817257, 0, -31, -31, 0},
            {-573651370, 846547415, -350488175, 1383134946, -346194202, 1, -31, -30, 0},
            {-423357494, 846547415, -423189954, 1073527069, -536656179, 2, -31, -29, 0},
            {317272270, 529761972, -846547415, 1636157772, -396724889, 9, -31, -31, 0},
            -24
        }
    };
    
    ANTIALIASING_ANTI_IMAGE_FILTER = 
    {
        IIR_BQ_DF1,
        {
            4,// Number of stages
            {797796629, 1595549954, 797796629, -2024280489, -961092092, 0, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, 2147091563, 1073741824, -2129558886, -1058145782, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, 2146788623, 1073741823, -2141995403, -1069628321, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, 2146649563, 1073741823, -2145398730, -1072816738, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -30 // So (Output shift)
        }
    };

    ANTIALIASING_ANTI_IMAGE_384_48_FILTER = 
    {
        IIR_BQ_DF1,
        {
            3,// Number of stages
            {1790004237, 326016728, 1790004237, 2059519380, -992808569, 0, -9, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, -1528006698, 1073741823, 2052652765, -1018427541, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, -1776457501, 1073741824, 2058815203, -1054717956, -34, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -32 // So (Output shift)
        }
    };

    ANTIALIASING_FILTER_48_TO_12 = 
    {
        IIR_BQ_DF1,
        {
            4,// Number of stages
            {1117196168, 923409481, 1117196168, 1899092475, -872997206, 0, -6, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, -1003900872, 1073741824, 1780627560, -951450522, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, -1408850494, 1073741824, 1681925433, -1020877858, -32, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1073741824, -1509528419, 1073741823, 1645520509, -1059888644, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -30 // So (Output shift)
        }
    };

    BROADSIDE_TUNNING_FILTER = 
    {
        IIR_BQ_DF1,
	{
		5,// Number of stages
		{850132554, 1700265108, 850132554, 1869889935, -849281396, 0, -5, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1077823275, -2136949480, 1059171976, 2136949480, -1063253427, -32, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1075824351, -2139893178, 1064538243, 2139893178, -1066620771, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1094677053, -2075003402, 1010736822, 2075003402, -1031672051, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1126479161, -2081609385, 990580584, 2081609385, -1043317922, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		-28 // So (Output shift)
	}
    };

    FRONT_BEAM_TUNNING_FILTER = 
    {
        IIR_BQ_DF1,
	{
		5,// Number of stages
		{850132554, 1700265108, 850132554, 1869889935, -849281396, 0, -5, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1077994759, -2140561515, 1062622232, 2140561515, -1066875168, -32, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1077933832, -2138530117, 1061125887, 2138530117, -1065317896, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1123703398, -2075401518, 977568261, 2075401518, -1027529835, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1140889763, -2077731567, 977546971, 2077731567, -1044694911, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		-28 // So (Output shift)
	}
    };

    REAR_BEAM_TUNNING_FILTER = 
    {
        IIR_BQ_DF1,
	{
		5,// Number of stages
		{850132554, 1700265108, 850132554, 1869889935, -849281396, 0, -5, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1076195480, -2141112272, 1064982830, 2141112272, -1067436487, -32, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1076083651, -2138882083, 1063392286, 2138882083, -1065734113, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1113343126, -2096929802, 1007572021, 2096929802, -1047173323, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1131402048, -2083260374, 987336803, 2083260374, -1044997028, -32, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		-27 // So (Output shift)
	}
    };

    SINGLE_MIC_TUNNING_FILTER = 
    {
        IIR_BQ_DF1,
	{
		5,// Number of stages
		{924678804, -1849357609, 924678804, 1812458559, -812514835, 0, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1461211764, -1936230880, 574661864, 1936230880, -962131804, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1197607905, -1578605107, 700964314, 1578605107, -824830396, -33, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{920768686, -1255372012, 854595438, 1255372012, -701622301, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		{1326809759, -0, 542329947, 0, -1590795765, -30, 1, 0, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
		-27 // So (Output shift)
	}
    };

    SFU_FC_HA_FILTER =
    {
        IIR_BQ_DF1,
        {
            4,// Number of stages
            {-444758425, 1073741824, 0, 1779033703, -0, 0, 1, -1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {424705305, -1059562126, 1073741824, 2119124253, -849410611, -32, 1, 0, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {786149094, -1315141480, 1073741824, 1315141480, -786149094, -31, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {1023515539, -1482984903, 1073741823, 1482984903, -1023515539, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -29 // So (Output shift)
        }
    };

    SFU_FC_HB_FILTER =
    {
        IIR_BQ_DF1,
        {
            3,// Number of stages
            {254480616, -939195094, 1073741824, 1878390189, -508961233, 0, 1, 0, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {618383810, -1196513510, 1073741824, 1196513510, -618383810, -32, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            {917308054, -1407884870, 1073741824, 1407884870, -917308054, -30, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -29 // So (Output shift)
        }

    // this is a passthrough!!!!    
    //     IIR_BQ_DF1,
	// {
	// 	1,// Number of stages
	// 	{1073741824, -2147343086, 1073601280, 2147343086, -1073601280, 0, 0, 0, -30 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
	// 	-30 // So (Output shift)
	// }
    };

    ANC_SECONDARY_FILTER =
    {
        IIR_BQ_DF1,
        {
            6,
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            -31
        }
    };

    ANTI_HOWL_FILTER = 
    {
        IIR_BQ_DF1,
        {
            1,// Number of stages
            {841941088, 1683882176, 841941088, 2132576043, -1058936995, 0, -14, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -31 // So (Output shift)
        }
    };

    ANC_LOW_PASS = 
    {
        IIR_BQ_DF1,
        {
            1,// Number of stages
            {639999477, 1279998955, 639999477, 2072972866, -1001731040, 0, -9, 1, -31 },	// b0, b1, b2, a1, a2, S0 (stage input shift), S1 (MA output shift), S2 (AR outputs shift), S3 (AR delay line input shift)
            -31 // So (Output shift)
        }
    };

    LIMITER_PARAMETERS =
    {
        LIMITER,
        {   
        //  GSm0, GSm1
            8304722, 83885,     // gain smooth
        //  ESmU0,   ESmU1
            4194304, 4194304,   // envelope smooth up
        //  ESmD0,   ESmD1
            8367636, 20971,     // envelope smooth down
        //  KLow     KUp
            4996776, 14082828, // knee thresholds (9dB)
        //  HC0      HC1        HC2        HC3         HC4        HC5
            8825263, -60131372, 165356217, -226595183, 138739640, 3282384 // knee coeffs
        }
    };

Nodes:
    //! TO DO... add a highpass filter to mics for all paths... not just ANC
    micFront                                                = Node(PDM_IN.0, CIC_N, CIC_M, CIC_R, CIC_Shift);
    micRear                                                 = Node(PDM_IN.1, CIC_N, CIC_M, CIC_R, CIC_Shift);
    micFeedback                                             = Node(PDM_IN.2, CIC_N, CIC_M, CIC_R, CIC_Shift);  // 3.072 MHz PDM -> 384 kHz PCM
    pdmOut                                                  = Node(PDM_OUT.0, 1, PDM_INTERPOLATION_FILTER);

    tdmMemIn                                                = Node(MEM_IN);
    fcSfuMemoryIn                                           = Node(MEM_IN);
    sfuFcMemoryOut                                          = Node(MEM_OUT);

    sfuFcLimiter                                            = Node(LIMITER.0, 0, LIMITER_PARAMETERS);

    micFeedbackPipe                                         = Node(PIPELINE.0);
    micFrontPipe                                            = Node(PIPELINE.1);
    micRearPipe                                             = Node(PIPELINE.2);

    resampler384To48kHzFrontMic                             = Node(RESAMPLER.0, -8, 0);
    resampler384To48kHzRearMic                              = Node(RESAMPLER.0, -8, 0);
    resampler12To48kHz                                      = Node(RESAMPLER.0, 4, 0);
    resampler48To12kHz                                      = Node(RESAMPLER.1, -4, 0);
    resampler48To384kHz                                     = Node(RESAMPLER.2, 8, 0);
    resampler48To384kHzTDM                                  = Node(RESAMPLER.2, 8, 0);

    compensationGain48to384                                 = Node(NORMSAT.0);
    tdmMemInNorm                                            = Node(NORMSAT.0);
    transparencyOutputNormsat                               = Node(NORMSAT.0);
    outputNormsatFinal                                      = Node(NORMSAT.0);
    frontMicNorm                                            = Node(NORMSAT.0);
    rearMicNorm                                             = Node(NORMSAT.0);
    feedbackMicNorm                                         = Node(NORMSAT.0);
    compensationGain12to48                                  = Node(NORMSAT.1);
    sfuFcPreLimiterNormsat                                  = Node(NORMSAT.1);
    sfuFcPostLimiterNormsat                                 = Node(NORMSAT.1);

    volumeControl                                           = Node(GFU.0, DUMMY_FILTER);
    AntiAliasing384to48FrontMicFilter                       = Node(GFU.0, ANTIALIASING_ANTI_IMAGE_384_48_FILTER);
    AntiAliasing384to48RearMicFilter                        = Node(GFU.0, ANTIALIASING_ANTI_IMAGE_384_48_FILTER);
    outerFrontMicHpf                                        = Node(GFU.0, DMIC_HIGH_PASS);
    feedforwardFilter                                       = Node(GFU.0,  ANC_FEEDFORWARD_FILTER); // 384
    outerRearMicHpf                                         = Node(GFU.0, DMIC_HIGH_PASS);
    innerMicHpf                                             = Node(GFU.0, DMIC_HIGH_PASS);
    feedbackFilter                                          = Node(GFU.0, ANC_FEEDBACK_FILTER);
    antiImage48to384                                        = Node(GFU.0, ANTIALIASING_ANTI_IMAGE_384_48_FILTER);
    secondaryFilter                                         = Node(GFU.0, ANC_SECONDARY_FILTER);
    ancLowPassFilter                                        = Node(GFU.0, ANC_LOW_PASS);
    singleMicFilter                                         = Node(GFU.1, SINGLE_MIC_TUNNING_FILTER);
    antiHowlFilter                                          = Node(GFU.0, ANTI_HOWL_FILTER);
    frontFirDelay                                           = Node(GFU.1, FIR_DELAY_FILTER);
    rearFirDelayFilter                                      = Node(GFU.1, FIR_DELAY_FILTER); //! this may need a sat/extended percision?
    frontBeamFilter                                         = Node(GFU.1, FRONT_BEAM_TUNNING_FILTER);
    rearBeamFilter                                          = Node(GFU.1, REAR_BEAM_TUNNING_FILTER);
    broadsideFilter                                         = Node(GFU.1, BROADSIDE_TUNNING_FILTER);
    antiImage48To384kHzTDM                                  = Node(GFU.2, ANTI_ALIASING_LOWPASS);
    sfuFcHaFilter                                           = Node(GFU.1, SFU_FC_HA_FILTER);
    sfuFcHbFilter                                           = Node(GFU.1, SFU_FC_HB_FILTER);
    fcSfuHaFilter                                           = Node(GFU.1, SFU_FC_HA_FILTER);
    fcSfuHbFilter                                           = Node(GFU.1, SFU_FC_HB_FILTER);

    micFrontSplitter                                        = Node(SPLITTER.0, 3); // 384
    micRearSplitter                                         = Node(SPLITTER.0, 2); // 384
    transparencySplitter                                    = Node(SPLITTER.0, 2);
    feedforwardSplitter                                     = Node(SPLITTER.0, 2);

    beamFrontMicSpliter                                     = Node(SPLITTER.1, 4);
    beamRearMicSpliter                                      = Node(SPLITTER.1, 3);
    sfuFcFilterSpliter                                      = Node(SPLITTER.1, 2);
    fcSfuFilterSpliter                                      = Node(SPLITTER.1, 2);
    sfuFcHaAllPassSpliter                                   = Node(SPLITTER.1, 2);
    sfuFcHbAllPassSpliter                                   = Node(SPLITTER.1, 2);

    feedforwardMixer                                        = Node(MIXER.0, 2); // 384
    ffFbMixer                                               = Node(MIXER.0, 2);
    feedbackFilterMixer                                     = Node(MIXER.0, 2);
    outputMixer                                             = Node(MIXER.0, 4); // 384 // This is a temporary addition of outputMixer input...
    fbSecMixer                                              = Node(MIXER.0, 2);
    broadsideMixer                                          = Node(MIXER.1, 2); // 48
    dmaFrontMixer                                           = Node(MIXER.1, 2);
    dmaRearMixer                                            = Node(MIXER.1, 2);
    beamMixer                                               = Node(MIXER.1, 4); // 48
    sfuFcGlpMixer                                           = Node(MIXER.1, 2);
    fcSfuGlpMixer                                           = Node(MIXER.1, 2);
    sfuFcGhpMixer                                           = Node(MIXER.1, 2);
    intermediaryTransparencyMixer                           = Node(MIXER.1, 2);
    
    //! TO DO: I should probably adjust to sat at 31 bits... not 23... up until the final normsat...
Configures:
    // .0 -> Front Beam
    beamMixer.0.InScaling                                  = 0;
    // .1 -> Rear Beam
    beamMixer.1.InScaling                                  = 0;
    // .2 -> Broadside Beam
    beamMixer.2.InScaling                                  = 0;
    // .3 -> Single Mic HS Beam
    beamMixer.3.InScaling                                  = 0;

    // .0 -> Raw Transparency (will need another normsat before the trans spliter potentially...)
    outputMixer.0.InScaling                                    = -2;  // 0 by default
    // .1 -> tdmMemInNorm (Radio, BT. Turn off when testing other things)
    outputMixer.1.InScaling                                    = 0;  // -3 by default
    // .2 -> ffFbMixer (ANC)
    outputMixer.2.InScaling                                    = -4;
    // .3 -> Sync Placeholder (ALWAYS -31)
    outputMixer.3.InScaling                                    = -31;      
    
    // .0 -> Band 1-7
    intermediaryTransparencyMixer.0.InScaling               = 1;
    // .1 -> Band 8
    intermediaryTransparencyMixer.1.InScaling               = 3;

    sfuFcPreLimiterNormsat.Scaling                          = -1 ;    // adjust the saturation point of band 8
    sfuFcPreLimiterNormsat.EnableSat                        = 1;
    sfuFcPreLimiterNormsat.Precision                        = 31;

    sfuFcPostLimiterNormsat.Scaling                         = 1;   // keep inverse of sfuFcPreLimiterNormsat.Scaling
    sfuFcPostLimiterNormsat.EnableSat                       = 1;
    sfuFcPostLimiterNormsat.Precision                       = 31;

    sfuFcGhpMixer.1.InOper                                  = "-";

    sfuFcGlpMixer.0.InScaling                               = -1;
    sfuFcGlpMixer.1.InScaling                               = -1;

    // level coming out of limiter
    transparencyOutputNormsat.Scaling                       = -4;  // default is -3
    transparencyOutputNormsat.EnableSat                     = 1;
    transparencyOutputNormsat.Precision                     = 31;

    outputNormsatFinal.Scaling                              = 0;
    outputNormsatFinal.EnableSat                            = 1;
    outputNormsatFinal.Precision                            = 23;

    compensationGain48to384.Scaling                         = 3;
    compensationGain48to384.EnableSat                       = 1;
    compensationGain48to384.Precision                       = 31;

    compensationGain12to48.Scaling                          = 2;
    compensationGain12to48.EnableSat                        = 1;
    compensationGain12to48.Precision                        = 31;

    antiHowlFilter.ExtendedPrecision                        = 1;
    antiHowlFilter.Saturate                                 = 1;

    ancLowPassFilter.ExtendedPrecision                      = 1;
    ancLowPassFilter.Saturate                               = 1;

    sfuFcHaFilter.ExtendedPrecision                         = 1;
    sfuFcHaFilter.Saturate                                  = 1;

    sfuFcHbFilter.ExtendedPrecision                         = 1;
    sfuFcHbFilter.Saturate                                  = 1;

    fcSfuHaFilter.ExtendedPrecision                         = 1;
    fcSfuHaFilter.Saturate                                  = 1;

    fcSfuHbFilter.ExtendedPrecision                         = 1;
    fcSfuHbFilter.Saturate                                  = 1;

    frontBeamFilter.ExtendedPrecision                       = 1;
    frontBeamFilter.Saturate                                = 1;
        
    rearBeamFilter.ExtendedPrecision                        = 1;
    rearBeamFilter.Saturate                                 = 1;
        
    broadsideFilter.ExtendedPrecision                       = 1;
    broadsideFilter.Saturate                                = 1;
                
    singleMicFilter.ExtendedPrecision                       = 1;
    singleMicFilter.Saturate                                = 1;

    AntiAliasing384to48FrontMicFilter.ExtendedPrecision     = 1;
    AntiAliasing384to48FrontMicFilter.Saturate              = 1;

    secondaryFilter.ExtendedPrecision                       = 1;
    secondaryFilter.Saturate                                = 1;
    // secondaryFilter.Reconfigurable                       = 1;

    volumeControl.VolumeEnable = 1;
    volumeControl.Volume = 0;  // Volume ID is 0

    fbSecMixer.EnableSat                                    = 1;

    dmaFrontMixer.1.InOper                                  = "-";
    dmaRearMixer.1.InOper                                   = "-";

    resampler384To48kHzFrontMic.Clock                       = CLK_AUD0;
    resampler384To48kHzFrontMic.Frequency                   = 48000;

    resampler384To48kHzRearMic.Clock                        = CLK_AUD0;
    resampler384To48kHzRearMic.Frequency                    = 48000;

    feedbackFilter.ExtendedPrecision                        = 1;
    feedbackFilter.Saturate                                 = 1;

    ffFbMixer.0.InOper                                      = "-";
    ffFbMixer.1.InOper                                      = "-";
    ffFbMixer.EnableSat                                     = 1;

    feedbackFilterMixer.1.InOper                            = "-";

    feedbackFilterMixer.0.Blocking                          = 1;
    feedbackFilterMixer.1.Blocking                          = 0;

    antiImage48To384kHzTDM.ExtendedPrecision                           = 1;

    antiImage48to384.ExtendedPrecision                      = 1;
    antiImage48to384.Saturate                               = 1;

    frontMicNorm.Scaling                                    = 2;
    frontMicNorm.EnableSat                                  = 1;
    frontMicNorm.Precision                                  = 31;
    
    rearMicNorm.Scaling                                     = 2;
    rearMicNorm.EnableSat                                   = 1;
    rearMicNorm.Precision                                   = 31;

    feedbackMicNorm.Scaling                                       = 0;
    feedbackMicNorm.EnableSat                                     = 1;
    feedbackMicNorm.Precision                                     = 31;

    tdmMemInNorm.EnableSat                                  = 1;
    tdmMemInNorm.Precision                                  = 31;
    tdmMemInNorm.Scaling                                    = -5;

    outputMixer.0.Blocking                                     = 0;
    outputMixer.1.Blocking                                     = 0;
    outputMixer.2.Blocking                                     = 0;
    outputMixer.3.Blocking                                     = 1;

    resampler48To384kHz.Clock                               = CLK_PDM0;

    micFeedbackPipe.Clock                                   = CLK_PDM0;
    micFrontPipe.Clock                                      = CLK_PDM0;
    micRearPipe.Clock                                       = CLK_PDM0;

    tdmMemIn.Clock                                          = CLK_AUD0;
    resampler12To48kHz.Clock                                = CLK_AUD0;

    resampler48To12kHz.Clock                                = CLK_AUD1;
    fcSfuMemoryIn.Clock                                      = CLK_AUD1;
    sfuFcMemoryOut.Clock                                     = CLK_AUD1;

    resampler48To12kHz.Frequency                            = 12000;
    micFront.Frequency                                      = 3072000;

Connects:
    Connect(micFront, micFrontPipe);
    Connect(micFrontPipe, frontMicNorm);
    Connect(frontMicNorm, micFrontSplitter);
    Connect(micFrontSplitter.0, AntiAliasing384to48FrontMicFilter);
    Connect(AntiAliasing384to48FrontMicFilter, resampler384To48kHzFrontMic);
    Connect(resampler384To48kHzFrontMic, beamFrontMicSpliter);
    Connect(beamFrontMicSpliter.0, dmaFrontMixer.0);
    Connect(beamFrontMicSpliter.1, broadsideMixer.0);
    Connect(beamFrontMicSpliter.2, singleMicFilter);
    Connect(beamFrontMicSpliter.3, frontFirDelay);
    Connect(frontFirDelay, dmaRearMixer.1);

    Connect(micFrontSplitter.1, outerFrontMicHpf);
    Connect(outerFrontMicHpf, feedforwardMixer.0);

    Connect(micRearSplitter.1, outerRearMicHpf);
    Connect(outerRearMicHpf, feedforwardMixer.1);    

    Connect(micRear, micRearPipe);
    Connect(micRearPipe, rearMicNorm);
    Connect(rearMicNorm, micRearSplitter);
    Connect(micRearSplitter.0, AntiAliasing384to48RearMicFilter);
    Connect(AntiAliasing384to48RearMicFilter, resampler384To48kHzRearMic);
    Connect(resampler384To48kHzRearMic, beamRearMicSpliter);
    Connect(beamRearMicSpliter.0, rearFirDelayFilter);
    Connect(rearFirDelayFilter, dmaFrontMixer.1);
    Connect(beamRearMicSpliter.1, broadsideMixer.1);
    Connect(beamRearMicSpliter.2, dmaRearMixer.0);
        
    Connect(dmaFrontMixer, frontBeamFilter);
    Connect(frontBeamFilter, beamMixer.0);
    Connect(dmaRearMixer, rearBeamFilter);
    Connect(rearBeamFilter, beamMixer.1);
    Connect(broadsideMixer, broadsideFilter);
    Connect(broadsideFilter, beamMixer.2);
    Connect(singleMicFilter, beamMixer.3);

    Connect(micFeedback, micFeedbackPipe);
    Connect(micFeedbackPipe, feedbackMicNorm);
    Connect(feedbackMicNorm, innerMicHpf);
    Connect(innerMicHpf, feedbackFilterMixer.0);
    Connect(feedbackFilterMixer, fbSecMixer.0);
        
    Connect(fbSecMixer, feedbackFilter);
    Connect(feedbackFilter, ffFbMixer.0);
    Connect(feedforwardMixer, feedforwardFilter);
    Connect(feedforwardFilter, feedforwardSplitter);
    Connect(feedforwardSplitter.0, secondaryFilter);
    Connect(secondaryFilter, fbSecMixer.1);
    Connect(feedforwardSplitter.1, ffFbMixer.1);
    Connect(ffFbMixer, ancLowPassFilter);
    Connect(ancLowPassFilter, outputMixer.2);

    Connect(tdmMemIn, resampler48To384kHzTDM);
    Connect(resampler48To384kHzTDM, antiImage48To384kHzTDM);
    Connect(antiImage48To384kHzTDM, tdmMemInNorm);
    Connect(tdmMemInNorm, outputMixer.1);

    Connect(beamMixer, sfuFcFilterSpliter);
    Connect(sfuFcFilterSpliter.0, sfuFcHaFilter);
    Connect(sfuFcFilterSpliter.1, sfuFcHbFilter);
    Connect(sfuFcHaFilter, sfuFcHaAllPassSpliter);
    Connect(sfuFcHbFilter, sfuFcHbAllPassSpliter);
    Connect(sfuFcHaAllPassSpliter.0, sfuFcGlpMixer.0);
    Connect(sfuFcHaAllPassSpliter.1, sfuFcGhpMixer.0);
    Connect(sfuFcHbAllPassSpliter.0, sfuFcGlpMixer.1);
    Connect(sfuFcHbAllPassSpliter.1, sfuFcGhpMixer.1);

    Connect(sfuFcGhpMixer, sfuFcPreLimiterNormsat);
    Connect(sfuFcPreLimiterNormsat, sfuFcLimiter);
    Connect(sfuFcLimiter, sfuFcPostLimiterNormsat);
    Connect(sfuFcPostLimiterNormsat, intermediaryTransparencyMixer.1);

    Connect(sfuFcGlpMixer, resampler48To12kHz);
    Connect(resampler48To12kHz, sfuFcMemoryOut);
    Connect(fcSfuMemoryIn, resampler12To48kHz);
    Connect(resampler12To48kHz, fcSfuFilterSpliter);
    Connect(fcSfuFilterSpliter.0, fcSfuHaFilter);
    Connect(fcSfuFilterSpliter.1, fcSfuHbFilter);
    Connect(fcSfuHaFilter, fcSfuGlpMixer.0);
    Connect(fcSfuHbFilter, fcSfuGlpMixer.1);    
        
    Connect(fcSfuGlpMixer, compensationGain12to48);
    Connect(compensationGain12to48, intermediaryTransparencyMixer.0);
    Connect(intermediaryTransparencyMixer, resampler48To384kHz);
    Connect(resampler48To384kHz, antiImage48to384);
    Connect(antiImage48to384, compensationGain48to384);
    Connect(compensationGain48to384, transparencyOutputNormsat);
    Connect(transparencyOutputNormsat, transparencySplitter);
    Connect(transparencySplitter.0, antiHowlFilter);
    Connect(antiHowlFilter, feedbackFilterMixer.1);
    Connect(transparencySplitter.1, outputMixer.0);

    Connect(micFrontSplitter.2, outputMixer.3);
    
    Connect(outputMixer, outputNormsatFinal);
    Connect(outputNormsatFinal, volumeControl);
    Connect(volumeControl, pdmOut);

SFU_CloseGraph();