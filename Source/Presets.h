#pragma once
// Factory presets. Band types: 0 Low Cut, 1 Low Shelf, 2 Bell, 3 High Shelf, 4 High Cut
namespace rz
{
struct PresetBand { bool on; int type; float freq, gain, q; };
struct Preset { const char* name; PresetBand b[6]; float character, input, output; };

static const Preset factoryPresets[] =
{
    { "Default (Flat)", { { false,0,   30, 0.0f,0.707f }, { true,1,  100, 0.0f,0.707f }, { true,2,  400, 0.0f,0.707f },
                          { true,2, 1500, 0.0f,0.707f },  { true,2, 5000, 0.0f,0.707f }, { true,3,16000, 0.0f,0.707f } }, 0.25f, 0, 0 },
    { "Voz",            { { true,0,   90, 0.0f,0.707f }, { true,2,  250,-2.5f,1.2f  }, { true,2,  500,-1.5f,1.4f  },
                          { true,2, 3000, 2.5f,1.0f  },  { true,2, 6500,-2.0f,4.0f  }, { true,3,12000, 3.0f,0.707f } }, 0.30f, 0, 0 },
    { "Guitarra",       { { true,0,   90, 0.0f,0.707f }, { true,2,  200,-2.0f,1.0f  }, { true,2,  800, 1.0f,1.2f  },
                          { true,2, 2500, 2.5f,1.1f  },  { true,2, 5000,-1.5f,2.0f  }, { true,4,11000, 0.0f,0.707f } }, 0.45f, 0, 0 },
    { "Viol\xc3\xa3o",         { { true,0,   80, 0.0f,0.707f }, { true,2,  180,-3.0f,1.4f  }, { true,2,  400,-1.0f,1.2f  },
                          { true,2, 2000, 1.0f,0.9f  },  { true,2, 5000, 2.0f,1.0f  }, { true,3,12000, 2.5f,0.707f } }, 0.20f, 0, 0 },
    { "Baixo",          { { true,0,   35, 0.0f,0.707f }, { true,1,   80, 3.0f,0.707f }, { true,2,  250,-3.0f,1.2f  },
                          { true,2,  800, 1.5f,1.0f  },  { true,2, 2500, 2.0f,1.5f  }, { true,4, 8000, 0.0f,0.707f } }, 0.50f, 0, 0 },
    { "Bateria",        { { true,0,   40, 0.0f,0.707f }, { true,2,   60, 3.0f,1.2f  }, { true,2,  400,-4.0f,1.5f  },
                          { true,2, 2500, 1.0f,1.0f  },  { true,2, 5000, 2.0f,1.0f  }, { true,3,12000, 3.0f,0.707f } }, 0.40f, 0, 0 },
    { "Teclado",        { { true,0,   40, 0.0f,0.707f }, { true,1,  100, 1.0f,0.707f }, { true,2,  300,-2.0f,1.0f  },
                          { true,2, 1500, 0.0f,1.0f  },  { true,2, 4000, 1.5f,0.9f  }, { true,3,10000, 2.0f,0.707f } }, 0.25f, 0, 0 },
    { "Sopros",         { { true,0,  100, 0.0f,0.707f }, { true,2,  250,-2.0f,1.2f  }, { true,2,  800, 1.0f,1.0f  },
                          { true,2, 2500, 1.5f,1.2f  },  { true,2, 4500,-2.0f,3.0f  }, { true,3, 9000, 1.5f,0.707f } }, 0.35f, 0, 0 },
    { "Violino",        { { true,0,  180, 0.0f,0.707f }, { true,2,  300,-1.5f,1.2f  }, { true,2,  800, 1.0f,1.0f  },
                          { true,2, 2500,-2.5f,3.0f  },  { true,2, 5000, 1.5f,1.2f  }, { true,3,10000, 2.0f,0.707f } }, 0.25f, 0, 0 },
    { "Sanfona",        { { true,0,   80, 0.0f,0.707f }, { true,2,  250,-2.5f,1.2f  }, { true,2,  800, 1.0f,1.0f  },
                          { true,2, 1800,-2.0f,2.5f  },  { true,2, 3500, 2.0f,1.0f  }, { true,3, 9000, 1.5f,0.707f } }, 0.35f, 0, 0 },
    { "Percuss\xc3\xa3o",      { { true,0,   60, 0.0f,0.707f }, { true,2,  120, 2.0f,1.0f  }, { true,2,  500,-3.0f,1.4f  },
                          { true,2, 2000, 1.0f,1.0f  },  { true,2, 6000, 3.0f,1.0f  }, { true,3,12000, 2.5f,0.707f } }, 0.30f, 0, 0 },
};
static constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
}
