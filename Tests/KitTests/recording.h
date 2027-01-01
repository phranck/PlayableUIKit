/**
 * @file recording.h
 * @brief Checksums of painted and moving books. Every build of the kit has to reach them, on each system and in the browser.
 *
 * They were recorded after all bindings had been compared with their design. `test-pixels.c` and `test-books.c` compare the
 * native builds, and `Web/Tests/renderer.test.js` reads the same rows for the one in the browser. A failing test prints the row
 * that belongs here.
 */
#ifndef RECORDING_H
#define RECORDING_H

#include <stdint.h>

/** @brief Checksums of one binding, each over spine, front and description. */
typedef struct {
    int binding;    /**< @brief Number of the binding. */
    uint64_t large; /**< @brief Of a large book, spine 58 and front 403 by 560 points. */
    uint64_t small; /**< @brief Of a small one, spine 24 and front 180 by 250 points. */
} recorded_binding;

/** @brief Checksums of one front, each over spine, front and description. */
typedef struct {
    uint64_t medium; /**< @brief On a ground of medium lightness. */
    uint64_t pale;   /**< @brief On a pale ground. */
} recorded_front;

/** @brief One row for each binding, in the order of their numbers. */
static const recorded_binding RECORDED_BINDINGS[] = {
    {1, 0x447FDF49909CB81F, 0xF39A042A8AF52D38},  {2, 0x11DE0809D0BC62ED, 0x3C2A046A3F120F49},
    {3, 0x4D8FBA0A8C4F7C70, 0x7A3491DAA163AA19},  {4, 0x2413644FB1582A41, 0x9F067CDCAAA15CA2},
    {5, 0xD1364121C4664062, 0x33002D526D32D889},  {6, 0x83C12B9B07CF3DCE, 0x12DB7ADD068A9666},
    {7, 0x0E77195E346B6982, 0x6E7860A55D8C9A67},  {8, 0xF65B529D020609F7, 0x4F5FBB998AB6D3EC},
    {10, 0x1DD5300D2223764B, 0x851993204245773C}, {11, 0x38E21BEA60CF17D1, 0xE1A903ED79C28D16},
    {12, 0xF41175EBA3A2C985, 0x457D18DE502F4BD5}, {13, 0x9BD39DF6BFBDE4D5, 0x73313AABF5C54379},
    {15, 0xB607F9DCB96B6790, 0xFFAC89E2BAA4B635}, {16, 0xC6FC5547B1242120, 0x729851CD4FF442F2},
    {19, 0xA01B6CCA95FC1813, 0xF7FB31A8E7568AC5}, {20, 0x7D5C5AD765E6CF91, 0xF379FCA1D3154D8D},
    {21, 0x2C0D8BF400315A3F, 0xACA76E1E503C8B0D}, {22, 0xBE205F523BAAC7E9, 0x480737A9874E070D},
    {23, 0xDA32B736490A5F6F, 0x9C4E2F9D8AC836F3}, {24, 0xB087089B2E96808B, 0xF0C26393E646A222},
    {25, 0xB713850BB35EADD1, 0x795768191D389D78}, {26, 0x80F010CE25B2A8E1, 0x1AB2623F951B81A9},
    {27, 0x51CCA763644E4331, 0x61E37F89325B2498}, {29, 0x884CB5FFEDBE62A8, 0x078F76A5058D745D},
    {32, 0xCEDC386A05AFF43A, 0x7D11BC8E683E0520}, {33, 0x972F8B0A15DE7C04, 0x3253792CA78B924E},
    {34, 0xBE960540876A0F76, 0x2844D45D9D280418}, {36, 0x0C09DD7961633759, 0x20E6C9F8B0922103},
    {38, 0x80066718FEA84487, 0xB9FDA1FCA565AF2E}, {39, 0x1DA37109BA497AFB, 0x95299DC555698577},
    {40, 0x91172DF0FDB8DC7D, 0xA3443E4EA6D7E76F}, {41, 0xE7B561872EC800D8, 0x29A6306B7298604B},
    {42, 0x73BEB892F0EF0660, 0x1518E50BBB186380},
};

/** @brief One row for each ::book_front without a sheet. */
static const recorded_front RECORDED_FRONTS[] = {
    {0x2CC972EDAB6FC21D, 0x1108BF0427B68334}, /* edge */
    {0x4183E76B24C4AF32, 0x7CE93C94A141E189}, /* running */
    {0xCB3A029D6D980A2C, 0x9E39E68144B7AB79}, /* melting */
    {0xE57482EE873491AE, 0xF78E869F6B44E8C9}, /* softened */
    {0x80B642063B364740, 0x7D36647E4CA67B1E}, /* recess */
    {0x025A9CA4D79DF097, 0x34A6DAB2041ACCBA}, /* frame */
};

/** @brief The same with a sheet, 580 points wide, which only the app has. */
static const recorded_front RECORDED_WIDE_FRONTS[] = {
    {0x8D26C1E82B8E660F, 0x3D61E983591C5B0C}, /* edge */
    {0x5183C6D55EDDE5CB, 0x703358B0D38F0D48}, /* running */
    {0x02F2A9D2C1C3754F, 0xC5D1E2A6412D2BF3}, /* melting */
    {0x43499492B9143D95, 0x2029AABDAE255DBE}, /* softened */
    {0x580C8F4C789E0C26, 0xEC711D2CC75861F1}, /* recess */
    {0x3DAAF3B88BE7CD56, 0x811DB9CA845A0288}, /* frame */
};

/** @brief Checksum of a spine for each title font, from number 1 on. */
static const uint64_t RECORDED_TITLE_FONTS[] = {
    0x63EEC2909F3170EF, 0xCE4E6F8BA8479AFE, 0x35EFC67459391A3B, 0x2393F1B443BF5F7B, 0x3FCA006BE1942A80, 0x05DF51C6541ED49C,
    0x362D6299F1643258, 0x77534A45FF75C071, 0x05D3994D81D7782D, 0x9542A2357BB45026, 0xFAD8BBD982C13ADA, 0x8EDBB61E4D011034,
    0x0F3423C55EABDE8C, 0x8981A25709909C26, 0x8ECB729D839F418D, 0x16FD1541A1932B8A, 0x2EFC4FA3A83AF8CF, 0xA5556567587D6FC2,
    0x43D3BBED34549F8E, 0xCF7BA6A24961F6E8, 0x9A3C06C329C17690, 0x6E7546FA12876D81, 0x33BE0790D518C5C5, 0x6BF28B4070C665C6,
    0xFA08605CF289F7EB, 0xD2611B0E24992158, 0xADC14FC8D3A290B4, 0x992B1C2E49E506A9, 0xB99B57D86901035B, 0x95D75A521E40F107,
    0x629F493493C5D342, 0xD4BD53F03B86B875, 0x218DB28AAE31B598, 0x8F15598952AAE171, 0x9ECF653DC698C0E3, 0x47853C15B48BCC5D,
    0xC51536B4E268E2F5, 0xD0B19B925876EF83, 0x16E99D9E054C2166, 0x5F368DE3A4AD3B00, 0x5AE1C3E07C107CC0, 0x9267C5ADE543EF82,
    0x4975348D2D4B346F, 0x1154BEB53CE0E34C, 0x5CF7776EE4540A45, 0x9F130B832B4EC833, 0xD41D18BA732F3329, 0x3B1D578D7000D0AB,
    0xB440A6A38F164CD4, 0xEBB68F5A01767C4A, 0x000998286A9AC0AD, 0xE39E31FE924BC86E, 0xA9D2301D9BCED9CF, 0x4349FD825DB524DE,
    0x98E4FB78403B189B, 0x3737C7FF20DDB03B, 0xEA16A372EB3786F0, 0x6516DC2902F3B3ED, 0x9F4C4D6D5843B76F, 0xD7D7F869EB88FC6D,
    0xE0F2D9E609970164, 0x7B4B176C0DF08518, 0x0472CF6E089F6A02, 0xC9E054DA84234F7C, 0x27BE973C135123FB, 0x5819B9982F0D3F5F,
    0x4B198829BC769186, 0xDC6305AAC6911C3A, 0xFD57A220660F34C1, 0x57842780A9558667, 0x7BE4B1BA9EF821F3, 0x075E5FC4BE65BB8A,
    0x2449786340373422, 0xE9D80D377EBF3294, 0xF369AB5F432CF449, 0xAF0457906B95812C, 0xB5ADDABB885009FE, 0x3BB9E6DA5A0948CA,
    0xE3F3C90F1D506733, 0x9C46C5F914D8C31C, 0x65632CDC99E8F8EF, 0x6391B35D9C08D1F1, 0xBD8F464F199FCBAE, 0x98B011B961589A42,
    0x6AFACF31BDB88D1F, 0x9552EC76F146FE0C, 0x7885754960B00597, 0xEA95BCAE76D8ADCF, 0xC0DAAC15D30D47E6, 0xD0D27058DFD79414,
    0xB2081019D1B1C49F,
};

/** @brief Checksum of the frames of a motion from a spine at 40, 20 with 58 by 560 points, grown by 1.02, to a front at 300, 60
 * with 403 by 560 points. */
static const uint64_t RECORDED_MOTION = 0xE0B0F20E6C9F17D7;

/** @brief Checksum of each example of a component over the light, the medium and the dark metal. */
static const uint64_t RECORDED_EXAMPLES[] = {
    0xE4600BD1606B3D16, /* Display, Blue */
    0x89163A0FA5B1B3CC, /* Display, White */
    0x45876D31DA9FDF7E, /* Display, Amber */
    0x9E826367BFAE47CA, /* Display, Small letters */
    0x7194BE536BAED2E6, /* Display, Tiny letters */
    0xE097676D95DF37CD, /* Display, Numbers */
    0x9F4CDC2E9101D941, /* Display, Faint */
    0xCC862BB688E66C99, /* Display, Dim */
    0x02D0DD16C5326BAA, /* Display, Bright */
    0xA992B780106052CC, /* Display, Brightest */
    0x7226DF4A5B546922, /* Display, In the middle */
    0x11B4463DA0ACB8B9, /* Display, At the right */
    0x5F462C5F55677422, /* Display, Running */
    0x1692BC388A889351, /* Display, Cut off */
    0x3F1A499EF6EB2DAC, /* Display, Several lines */
    0xC0A0A36DDFA54F93, /* Display, Downwards */
    0x5256487279908119, /* Display, Empty */
    0x944A711AA8CD3C83, /* Display, Drawing of the host */
    0x75BD676F403A72A0, /* Display, Bars from the middle */
    0xEDA80624C7D22988, /* Display, Oscilloscope */
    0x6CBBF2EF1C9AA06A, /* Display, Waterfall */
    0x3A2499A1B75F03AB, /* List, Nothing is heard */
    0xBCA9F11756A03D80, /* List, One is heard */
    0xDE38FC33F7AEE393, /* List, Chosen with the keys */
    0x00240BC0A91E3CAE, /* List, Two texts */
    0x7FD33BA9BD32C9D4, /* List, Below a pointer */
    0x7A9BAE9A22F7E0B7, /* List, Below a finger */
    0x0D88C9BB9271951E, /* List, More contrast */
    0xFB11D2F4AC29938A, /* List, Empty */
    0xF7D52E8D80031832, /* Plate, Flat */
    0xEAFE31FAFF129F42, /* Plate, With an edge */
    0x36ADEF6598D3E7CB, /* Plate, Near */
    0x4BE5766294509FBB, /* Plate, High */
    0x588C45129D58E71D, /* Recess, Slot */
    0x2045598C18A45110, /* Recess, For a display */
    0x5A5E04B37E62ABF5, /* Recess, With a seam */
    0x749DC74AAF68E5B8, /* Recess, To write in */
    0x38491E6801968674, /* Recess, While somebody writes */
    0xE6ABFFAE40EE01C8, /* Recess, To read in */
    0x7464E476D1696731, /* Lamp, White */
    0x48B876F22F0C8F51, /* Lamp, Green */
    0x98B0B9C3E0991C73, /* Lamp, Yellow */
    0xFD2593F40C8D4162, /* Lamp, Amber */
    0x73FA79BDF03E7CA2, /* Lamp, Red */
    0x1DB43F5DB6D35EE0, /* Lamp, Blue */
    0x283EFA29A2858184, /* Lamp, Out */
    0x4679A4E4EDBF77D1, /* Lamp, Half */
    0x1411A0C3D9ADA095, /* Lamp, Blinking */
    0xAAA20CA18882DED7, /* Lamp, Blinking calmly */
    0xCD01ACE137A5F666, /* Lamp, Blinking with less motion */
    0x881CE1DD1FBC5705, /* Lamp, In a key of the toolbar */
    0x3E6BBD5F837E8664, /* Lamp, In a cap */
    0x022008CD32D225E6, /* Lamp, Long in a cap */
    0xF78FDAFD6E90CFCA, /* Lamp, In a tile */
    0xA5A2BB2A93FDFE3E, /* Key with a dish, Gray */
    0x907CD25DBECF810E, /* Key with a dish, Yellow */
    0x4DF474AA839844ED, /* Key with a dish, Red */
    0xEF84CED00D8C7616, /* Key with a dish, Green */
    0x8362BE3F3496FD47, /* Key with a dish, Amber of the display */
    0xF0F7DE6230C2A0CE, /* Key with a dish, Blue of the display */
    0xB7993D78C6B38C91, /* Key with a dish, White of the display */
    0x8021C5AA3805B80D, /* Key with a dish, Alarm */
    0x192E00E337A1F38E, /* Key with a dish, Down */
    0x8EF222697ACAC687, /* Key with a dish, Locked */
    0xE57C7B8ACC1C64EE, /* Key with a dish, Focused */
    0xF1F9267001EF3707, /* Key of the toolbar, Up */
    0xC53D1E6BFC7B9021, /* Key of the toolbar, Down */
    0x71EEF5CBBA92DF52, /* Key of the toolbar, Locked */
    0xA03CFBFAE8B5F374, /* Key of the toolbar, Focused */
    0x29A2906B8CAED64E, /* Round key, Gray */
    0xBAAF153178143A72, /* Round key, Yellow */
    0xB7A642C20CBEA8B2, /* Round key, Red */
    0x3FB6545B86524DB6, /* Round key, Green */
    0xB3F9EF624A52EEDE, /* Round key, Amber of the display */
    0xC92F6364FCCE6B6A, /* Round key, Blue of the display */
    0x85A2F5913BBAFC82, /* Round key, White of the display */
    0x4341A0C19E218DDE, /* Round key, Alarm */
    0x8AD01F1158D0AE02, /* Round key, Down */
    0x643302420058C2CF, /* Round key, Locked */
    0x3C4485877AE02D7F, /* Round key, Focused */
    0x2BB3100C297A8FDB, /* Square key, Gray */
    0x996FCAB7CCB2CA2F, /* Square key, Yellow */
    0xB47AA90753FEBF33, /* Square key, Red */
    0xF2753C7209C3A65B, /* Square key, Green */
    0x7E96D3B357278FDB, /* Square key, Amber of the display */
    0xBF57880F98EA32E3, /* Square key, Blue of the display */
    0x8117000E8F7A4807, /* Square key, White of the display */
    0xFE17E6EE04F8F22B, /* Square key, Alarm */
    0x45637F0FF4F6E9EA, /* Square key, Down */
    0x73DB83AAB980640A, /* Square key, Locked */
    0x576DD07D9367AEDB, /* Square key, Focused */
    0x626F3F1EE4F8ED6A, /* Flat key, Gray */
    0x74663009C2625B72, /* Flat key, Yellow */
    0xE740E4D230F19526, /* Flat key, Red */
    0x6A8BB6586189EBC2, /* Flat key, Green */
    0x31FDE9BF4FCDA0A2, /* Flat key, Amber of the display */
    0x81FBAA98D4B305D6, /* Flat key, Blue of the display */
    0x8BD18ED086617AAA, /* Flat key, White of the display */
    0x7ADEA44E97C58526, /* Flat key, Alarm */
    0xF82899548AFF998C, /* Flat key, Down */
    0xB876700C032D95DB, /* Flat key, Locked */
    0xB9C9E37B33D3B52C, /* Flat key, Focused */
    0x2EBFCDAEAC271CAF, /* Tile as a key, Up */
    0x5A23DF3389E8CDE3, /* Tile as a key, Down */
    0x508E0E535AF2F7A6, /* Tile as a key, Locked */
    0x2ADC523B2BE38CB5, /* Tile as a key, Focused */
    0x5D57E302ED236ACB, /* Picture as a key, Up */
    0x7F12CEEDBA8B47D8, /* Picture as a key, Down */
    0xF265965FF9917AC6, /* Picture as a key, Locked */
    0x1C2A49C1FAA0BB3E, /* Picture as a key, Focused */
    0x8D7A7451F0EB773C, /* Caption, Word */
    0x8313B9F0E9EE03D7, /* Caption, Minus */
    0x1F80ABA218CB298F, /* Caption, Plus */
    0xFFD8FDEC0AE35478, /* Fader, Silent */
    0x82A072EADE4C7BF6, /* Fader, Half */
    0xB7501168625F411F, /* Fader, Full */
    0x58D852129FC29C6F, /* Fader, In steps */
    0x00609FCF61D4BCC7, /* Fader, Locked */
    0x0A5C97E1F6B6B3B8, /* Fader, Focused */
    0x1836C5513F220E9F, /* Scroll bar, At the beginning */
    0xB62523AADC65F10A, /* Scroll bar, In between */
    0xE985030ADB579067, /* Scroll bar, At the end */
    0xAC484ED7B25BD0D7, /* Scroll bar, Everything in sight */
    0xF4F356E895618896, /* Scroll bar, Locked */
    0x5C6FD98F12886A4F, /* Scroll bar, Focused */
    0xC425FFE5CAF3EBA9, /* Text field, Empty */
    0x1B622CA77CCA2C89, /* Text field, At rest */
    0x5CCC8F54C859198F, /* Text field, With the mark */
    0x76A02F9F9245554A, /* Text field, With less motion */
    0x35707FE9BA51C51D, /* Text field, With a selection */
    0x7D520A4691913F47, /* Text field, Hidden */
    0xE997D8A2F3C25B33, /* Text field, Longer than its field */
    0x578DBFDB719D7DBE, /* Text field, Locked */
    0xE729DE3591218121, /* Label, On the metal */
    0x0BF4926B1C360B32, /* Label, Softer */
    0xF022F4413F90D34E, /* Label, Dimmed */
    0xEC554515A711C8D2, /* Label, In the middle */
    0x14F68EDC8CD58093, /* Label, At the right */
    0xB03D50891DDDABCC, /* Label, Cut off */
    0xE0D641567B37DB24, /* Label, Several lines */
    0xFBC34A6240F42736, /* Label, On a head */
    0x911C4F06AA0D39EE, /* Label, Name on a head */
    0xFE947F2F1FB1D360, /* Label, On a gray key */
    0x5034F24CC1015D45, /* Label, On a green key */
    0x08549C026DAA5377, /* Label, On an alarming key */
    0x7044E2B8346DBDC7, /* Sign, On the metal */
    0xD33029068B4D030F, /* Sign, Softer */
    0xDF10376E2B433B1F, /* Sign, Dimmed */
    0xA981A0580A92E510, /* Sign, On a head */
    0xE4DDF9BECF0CCCDD, /* Sign, On a gray key */
    0x717AFE3BCABA0C8D, /* Sign, On a yellow key */
    0xAA44D21ED8CA92A1, /* Sign, On an alarming key */
    0x3C624F722142B61D, /* Picture, With corners */
    0x2D69583830A51326, /* Picture, With round corners */
    0xCCAC7A316A3C34F1, /* Picture, Dimmed */
    0xD44E8EF4A2567D01, /* Picture, Let into a cap */
    0xB12505A17D4A5D35, /* Tile, Of the metal */
    0x37F0BFCD71C37D8E, /* Tile, At both ends */
    0x769A45741956104C, /* Tile, Head */
    0x37817673936B8A22, /* Tile, Floating head */
    0x8D9BA346F7694062, /* Panel, Card */
    0xD3470A597C25C91A, /* Panel, Card with a foot */
    0xDBDD2EEBC3ED7D8E, /* Panel, Floating */
    0x7E2AC53CFCD1B14C, /* Text, With a link */
    0xA5B2BC82E524BC53, /* Finished key, Lamp off */
    0xEEC9199B49AF878B, /* Finished key, Lamp on */
    0x5EBF3520FC83ABC1, /* Finished key, Sign */
    0x0E78B186C479B5DD, /* Finished key, Sign on yellow */
    0x0F4E40CE105E86E2, /* Finished key, Small picture */
    0x42C7203DC1A17DFC, /* Finished key, Word */
    0x7C99FDC84CC04D55, /* Finished key, Lamp and word */
    0x555F44507D206B76, /* Finished key, Sign and word */
    0x8354AE0DD7FF5677, /* Finished key, In a tile */
    0x711CE2622C0DEA80, /* Finished key, Lamp in the corner of its tile */
    0x3A3FD5CECD37CE94, /* Finished key, Picture in a tile */
    0x01F673733FD64FD7, /* Finished key, Down */
    0xFF67CAA1670DE2EF, /* Finished key, Locked */
    0xE0850EF72CE62CAA, /* Finished key, Focused */
    0x13833DDCAE96B4B4, /* Module, Display alone */
    0xE084B95233C4D297, /* Module, Key without a fader */
    0xC724144DF9F8FF4F, /* Module, Speaker that plays */
    0x71478EA16DBFD150, /* Module, Speaker that is silent */
    0xFE9A70685C7FA94D, /* Module, More contrast */
    0x4DB23EC2CEB695ED, /* Way to a page, Name and note */
    0x61866E54D45969C6, /* Way to a page, Picture and second line */
    0x654F5465C531C88C, /* Way to a page, Its page is open */
    0x7A44AAFCF1FECFE5, /* Way to a page, Its page is not open */
    0xFC66161E54727E6D, /* Way to a page, Too long */
    0x227E6C4D8478EA1E, /* Way to a page, Locked */
    0x36A91695AD67DEC0, /* Way to a page, Focused */
    0xBC4D2FE1FBF2A9BD, /* Head of a page, First page */
    0xA2D68290A66E993E, /* Head of a page, Page with a way back */
    0x38CB1F6CB53E3423, /* Head of a page, Long title */
    0xF3E3BEC64CBFC2DD, /* Head of a page, Less motion */
    0x101B255E97B32367, /* Head of a page, Focused */
    0x6B88869CE0B4E9AA, /* Alert, Title alone */
    0x491EAEE0CE08BE99, /* Alert, Question */
    0x7951276259CB3D7E, /* Alert, Long keys */
    0xF283D7147F7FE1C6, /* Block, One of several */
    0x3B2E9B32A3D76473, /* Block, Two rows of switches */
    0x51C9F4635B5ECD9A, /* Block, Display between keys */
    0x7FFF89B495713A30, /* Block, Words alone */
    0x96D5B3689AFAA071, /* Block, Without a head */
    0xC53B2DBC212912CC, /* Block, Room for a preview */
    0x02BD6E910547A400, /* Block, Scrolled below its head */
    0x96F5E7456FB931F9, /* Block, Pictures */
    0x6C3D82D805639867, /* Form, At rest */
    0xDB90F46E6BB569C3, /* Form, While somebody writes */
    0x5107FF0314E54EB5, /* Page of settings, On a phone */
    0xD1F5194793A0967C, /* Page of settings, Below an alert */
};

#endif
