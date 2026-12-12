// Every program the port knows, by its SHA-256: one list for the loader (which profile runs it: loader/src/build_profile.h)
// and the launcher (which game and edition a folder or an image holds, and what it must hold besides: launcher/src/install.cpp).
// Before this list (docs/33) each kept its own and a build added to one could be missed in the other.
//
//   X(sha256, file, editions, need, profile)
//     file      the program's file name on the disc
//     editions  the launcher's editions it belongs to (install.cpp, a mask of E_*): the main program's is its edition
//     need      Main: default.xbe, tells the edition; Bundled: must be there beside it; Other: known to the loader only
//               (the downloader and updater, the dashboard, BLACK); TitleUpdate: a title update's program on the hard
//               disk (TDATA\<title>\$u), which the loader runs instead of the disc's program of that name when it is newer
//               (loader main.cpp); the launcher's DLC page checks 2004's default.xbe
//     profile   the loader's BuildProfile (the same profile for builds that differ only outside the code: certificates,
//               signatures, a patched start-up byte)
// A token used in only one column is seen by only one program: the launcher's expansion leaves profile out and the
// loader's editions and need.

// ---- Ninja Gaiden Black
X("aa3c5bec2923f83ccb37fe6a63ea5516b26d477b53c679a1620d19e4a8e4e8f6", "default.xbe", E_X21, Main, kProfileNgbHurricaneX21)
X("535778c8a4623195c8f320b85d2d139f20ff13c020d40150adaed54cfdeffc38", "default.xbe", E_X21JP, Main, kProfileNgbHurricaneJp)
X("00cef52546618eb0149d7895f9042403e95f361b5483aac38933e799c67a50e1", "default.xbe", E_BASICX2, Main, kProfileNgbBasicX2)
X("df1d2af0154d771f42b77ec4df03a862417ac457ff0d39fec846c40cb55ffbda", "default.xbe", E_US, Main, kProfileNgbUs)
// the US release with its retail certificate (Redump / extract-xiso dumps)
X("5fa3997b0d518a9db3867ca6ae2942c99e5349fd138f536ff56772e1a0202200", "default.xbe", E_US, Main, kProfileNgbUsRetail)
// the Japan / Korea release: the US build signed for region 2
X("667b6c04e0952ebf39848ea59ab8f8457ae3136c3d115f268557d861eeade6ce", "default.xbe", E_JK, Main, kProfileNgbJapanKorea)
X("476d4287c42b5489161c8ee9d205deb9aa7ab2db4a4e1206baca82a841ab2dd5", "NinjaTomoe.xbe", E_JK, Bundled, kProfileNinjaTomoeRetail)
X("e70093e0c7fa0c61b2da996323a7407b017eebbb49a94135d6149cf4ced88955", "NinjaTrilogy.xbe", E_JK, Bundled, kProfileNinjaTrilogyRetail)
// the European release: compiled anew (its own profile and tables); its arcade programs are the US ones signed for it
X("b61f6eb5fba029aa39a688c6300661c35d69d618afd1c7b6a1573f989480d618", "default.xbe", E_EU, Main, kProfileNgbEurope)
X("723083bc1d933e70578c52959589b7b4c50640d0090a0fffc6c454abcbc3c628", "NinjaTomoe.xbe", E_EU, Bundled, kProfileNinjaTomoeRetail)
X("2957569a1bbac8fbd4bd6a6f643bb9d60351827e397ba9718e3119f035b582be", "NinjaTrilogy.xbe", E_EU, Bundled, kProfileNinjaTrilogyRetail)
// the arcade Ninja Gaiden (Japanese, US): in every edition; the original's or as signed on retail discs
X("2aff93ad098b3b5762d294d9c17a44c36d04bfa31843e413cf5e2963f14282ff", "NinjaTomoe.xbe", E_NGB_US_BASED, Bundled, kProfileNinjaTomoe)
X("8d761be1789bb9d000d561debab5bb6c8d7be376d7dec452f6020043e0b653f8", "NinjaTomoe.xbe", E_NGB_US_BASED, Bundled, kProfileNinjaTomoeRetail)
X("31f8efd073abba2ac339ee44f4b13011844afc470b166f826dc12f6b79ff5621", "NinjaTrilogy.xbe", E_NGB_US_BASED, Bundled, kProfileNinjaTrilogy)
X("c86ed2baa91f204b176b7329bc087ed499b1ecd4146a62bfc493a161a1b44330", "NinjaTrilogy.xbe", E_NGB_US_BASED, Bundled, kProfileNinjaTrilogyRetail)
// the SNES trilogy x2.1 added (Japanese, US)
X("b5b8754e6008f3b2e773c1eb9afe50ee9decebf0eadb945a9953369b1b9f4f31", "NinjaFCJ.xbe", E_X21 | E_X21JP, Bundled, kProfileNinjaFCJ)
X("9fac4bb5162b8a99c65c0fbb6289ee81db4c42bdbd253807e74261a68e3399b1", "NinjaFCU.xbe", E_X21 | E_X21JP, Bundled, kProfileNinjaFCU)

// ---- Ninja Gaiden (2004)
X("bea2a85eea7e6e0ba6c3e201966a46b24b27e25b3307a29bc3de5b4254791308", "default.xbe", E_NG04, Main, kProfileNg04Disc)
// Redump's "Ninja Gaiden (USA, Asia)": each program without the one byte the files above carry in XapiInitProcess
X("86c23d787ecf9f6400b9378544a49b62cfdd478dc04d6ef01ceed2a6429e84c0", "default.xbe", E_NG04, Main, kProfileNg04Disc)
X("d2aeab806769813bdf8a57449beb5725c02269b83e0a50f72768794f62986b1e", "NinjaTomoe.xbe", E_NG04, Bundled, kProfileNg04Tomoe)
X("a8f6a2e484024a9ac6b3a156d3b1b7b5b67ddd3d8407648c9e1f81e5f2d30391", "NinjaTomoe.xbe", E_NG04, Bundled, kProfileNg04Tomoe)
X("18eaadc569f31dd239545444ba27fc7b9956177f344e9b421d440a1bc6786ca4", "NinjaTrilogy.xbe", E_NG04, Bundled, kProfileNg04Trilogy)
X("e4fcb8ace1f73172633991c8ddacb924700abe7639a3efd6f3195e2d320343ee", "NinjaTrilogy.xbe", E_NG04, Bundled, kProfileNg04Trilogy)
X("fcce4a17781b5a84483b821e0e8e39f4b4ea97e6b386cbb206f2b6df887f04ce", "downloader.xbe", E_NG04, Other, kProfileNg04Downloader)
X("3bc7c979bc0f4b641f25a376afbc98e6ec614b2e5080b64feae022d9cce9e573", "downloader.xbe", E_NG04, Other, kProfileNg04Downloader)
X("ca827a33c4b82e41f6eb3c10f78277ca4c01a329aa8c5ab49981bad4eb9097c3", "update.xbe", E_NG04, Other, kProfileNg04Updater)
X("1023bafc5362928eee2a6429c86dcb5bb91c3aa03e58392e81f3def6ad4d56c8", "update.xbe", E_NG04, Other, kProfileNg04Updater)
// the European disc 1.10.05: compiled anew (its own profile and tables); its downloader and updater are the US disc's
// signed for it (code byte for byte the same); its two SNES programs are builds of their own
X("a43a7fa7af24a1e1fb4d3e81be3a3bd7f2630d44b66a1a407907d31a075824a1", "default.xbe", E_NG04EU, Main, kProfileNg04Europe)
X("0d86cdfa5299528fc5f33b3b7a5be71ed4e278f0e0dab0104cbdcd439d2cd2f2", "downloader.xbe", E_NG04EU, Other, kProfileNg04Downloader)
// the same two as signed (the XDK start-up check's byte as it was: default.xbe 0x2FC3D0, downloader.xbe 0xD895, 0x7D where
// the disc files above have 0xEB; worked out from them, 2026-12-10, as the US disc's Redump files are)
X("369edf728cf4f5ae850d42918af82530548359936bc1e3ef8d1646b52a8e0179", "default.xbe", E_NG04EU, Main, kProfileNg04Europe)
X("aa7fd76792a9b69d1fedda63ab9d1f9a452fd3f5f6e152e81b7d28b53fd5abb6", "downloader.xbe", E_NG04EU, Other, kProfileNg04Downloader)
X("20f918ff8bda5f3422cf3ab213ad1190efd2d840dedf2bd6e9ac2e775bfb9204", "update.xbe", E_NG04EU, Other, kProfileNg04Updater)
X("ed90f512d9c5e8d53f1fc5e5217134a710eedba96e59319e6cd3509fb75a1528", "NinjaTomoe.xbe", E_NG04EU, Bundled, kProfileNg04EuTomoe)
X("1c8c4ed63b343da44fbdd962cee2ec21e72818f03065fb7dd5575778de7fdf74", "NinjaTrilogy.xbe", E_NG04EU, Bundled, kProfileNg04EuTrilogy)
// the title update 1.06.04 (TDATA\54430003\$u on the hard disk: the game program runs it instead of the disc's)
X("86475ba502c0e7f147334b167041c3fd310f8fb34f9e77b0ee6e6866e0764ee3", "default.xbe", E_NG04, TitleUpdate, kProfileNg04Tu)
X("a99574a8ac0d17702b20e4e5821372ab964cfdbecdaee6d4863f296d924b2e92", "downloader.xbe", E_NG04, TitleUpdate, kProfileNg04DownloaderTu)
// the European disc's title update 1.14.05 (Insignia, 2026-12-10): its own build of the game, and the US update's
// downloader signed for it (every section the same)
X("9d0602d50c1571ea3fb4b96157f5927122642d308183d25bc83479181a3240b4", "default.xbe", E_NG04EU, TitleUpdate, kProfileNg04EuTu)
X("ebd768a087dc14afa696ab81072163ffa84398baa2a85d7ad91aa6907f213a99", "downloader.xbe", E_NG04EU, TitleUpdate, kProfileNg04DownloaderTu)

// the Japanese shop demo (title 54438003, 2004-01-21): a build of its own, no bundled programs
X("74444adbcb245694db22250024ef245d49e5dc2308755a48080238067d0b49ee", "default.xbe", E_NG04JPD, Main, kProfileNg04JpDemo)

// ---- not a game of the launcher's
X("df2739c372d254a90aeeccf5971d12097f22d89fbb90db021fda96dd4deb68f6", "default.xbe", 0, Other, kProfileBlack) // BLACK (Criterion), black-pc's
X("ffe013d6067025281bc3c9bc9f9b62c99107baafdfb1005c2e98ae6dbc74714d", "xonlinedash.xbe", 0, Other, kProfileXod)
