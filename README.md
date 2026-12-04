# Vexrium SCOS v2.3 — Win32 PC/SC T=0 SegWit Signer & Testnet4 Faucet

![Vexrium Faucet UI](faucet_2.jpg)

> **Native C++ Win32 desktop utility for DaVinci SCOS smart cards (`T=0` / PC/SC), automated P2WPKH derivation, BIP143 SegWit signing, `low-S` ECDSA normalization, and live Bitcoin Testnet4 broadcasting.**

## Highlights

* **Smart Card `T=0` / PC/SC Integration:** Connects to smart card readers via WinSCard (`SCardEstablishContext`, `SCardConnect`, `SCardTransmit`) with automatic `61 XX` (`GET RESPONSE`) and `64 XX` / `61 XX` multi-chunk signature retrieval (`00 86 ...`).

* **16 Key Slots (`00`–`0F`):** Selectable slot dropdown supporting PIN verification (`00 20 ...`), PUK unlock (`00 28 ...`), and public key retrieval (`00 84 06 <slot> 00`).

* **P2WPKH & BIP143 Workflow:** Automatically derives compressed public keys (`02`/`03`), computes `HASH160` (`RIPEMD160(SHA256(pubKey))`), encodes Bech32 SegWit addresses (`tb1q...` / `bc1q...`), fetches UTXOs over HTTPS (`WinINet`), constructs BIP143 sighashes, and builds raw SegWit transactions.

* **Automatic `low-S` Normalization:** Detects `secp256k1` signatures where `s > N / 2`, computes `N - s` in 256-bit arithmetic, and re-encodes minimal canonical DER (`30 ...`) signatures so nodes accept transactions without `Non-canonical signature: S value is unnecessarily high` rejections.

* **Multi-Language UI & Live Debug Log:** Built-in dropdown language switcher (`FR` default, `EN`, `DE`, `IT`, `ES`, `PT`) updating both interface labels and live PC/SC / HTTP debug logs on the fly.

## Repository Structure

| File | Description |
| ----- | ----- |
| `main.cpp` | Single-file Win32 C++ source code (MBCS / Visual Studio 2005 compatible) |
| `VexriumFaucet.exe` | Pre-built Windows binary *(update filename if your output `.exe` has a different name)* |
| `faucet_2.jpg` | UI preview of the live application |
| `README.md` | Project documentation and beginner compilation guide |

## Quick Start

### Option 1: Run the Pre-Built Binary

1. Download `VexriumFaucet.exe` from the repository or the **Releases** page on [github.com/Vexrium](https://github.com/Vexrium).

2. Connect your PC/SC smart card reader to your Windows PC and insert your SCOS smart card.

3. Run `VexriumFaucet.exe`.

4. Choose your **Slot** (`00`–`0F`) and **Language** (`FR` by default), enter your **PIN**, and click **Auto Complet** (check **Diffuser TX** if you want to broadcast the signed transaction to the network).

### Option 2: Compile from `main.cpp` in Visual Studio (Beginner Step-by-Step Guide)

Even if you are new to Visual Studio or Windows C++ development, you can build `main.cpp` yourself by following these steps carefully. The code is written for **Visual Studio 2005 (MBCS)** and uses standard Windows APIs (`windows.h`, `commctrl.h`, `winscard.h`, `wininet.h`), so no external third-party C++ libraries are required.

#### Step 1: Create a New Win32 Project

1. Open **Visual Studio** (Visual Studio 2005 or a newer version with the **Desktop development with C++** workload installed).

2. Go to **File** -> **New** -> **Project...**.

3. Under project templates, select **Visual C++** -> **Win32** (or **Windows Desktop** in newer Visual Studio versions).

4. Choose **Win32 Project** (or **Windows Desktop Application**).

5. Enter a project name (for example, `VexriumFaucet`), pick a folder location, and click **OK**.

6. In the **Win32 Application Wizard**:

   * Click **Next** (or **Application Settings**).

   * Under **Application type**, select **Windows application**.

   * Under **Additional options**, check **Empty project** (recommended so Visual Studio does not generate extra template files).

   * Click **Finish**.

#### Step 2: Add `main.cpp` to Your Project

1. Download `main.cpp` from this repository and place it inside your project folder.

2. In Visual Studio's **Solution Explorer** panel (usually on the right):

   * Right-click the **Source Files** folder.

   * Select **Add** -> **Existing Item...**.

   * Select `main.cpp` and click **Add**.

#### Step 3: Configure Character Set to Multi-Byte (MBCS) — Crucial!

Because `main.cpp` uses ANSI/MBCS Win32 functions (such as `CreateWindowExA`, `SetDlgItemTextA`, and `SCardConnectA`), your project must use **Multi-Byte Character Set** rather than Unicode:

1. In **Solution Explorer**, right-click your **project name** (not the solution) and click **Properties** (or press `Alt + Enter`).

2. At the top of the **Property Pages** window:

   * Set **Configuration** to **All Configurations** (so both `Debug` and `Release` get the setting).

   * Set **Platform** to **Win32** (or **x86**).

3. In the left tree, expand **Configuration Properties** -> **General**.

4. Find **Character Set** on the right.

5. Change it from **Use Unicode Character Set** (or **Not Set**) to **Use Multi-Byte Character Set**.

6. Click **Apply**.

#### Step 4: Verify Windows Libraries and Headers

1. `main.cpp` already includes `#pragma comment(lib, ...)` directives for:

   * `winscard.lib` (PC/SC smart card communication)

   * `wininet.lib` (HTTPS requests to block explorer / mempool APIs)

   * `comctl32.lib` (Common Windows controls)

2. Normally, Visual Studio automatically finds the Windows SDK headers and `.lib` files. If you ever get a missing header or `.lib` error:

   * Open **Project Properties** -> **Configuration Properties** -> **VC++ Directories** (or **C/C++** / **Linker** settings depending on your Visual Studio version).

   * Ensure the Windows SDK `Include` path is listed under **Include Directories** and the Windows SDK `Lib` path (for `x86` / `Win32`) is listed under **Library Directories**.

   * You can also explicitly add `winscard.lib;wininet.lib;comctl32.lib;` under **Configuration Properties** -> **Linker** -> **Input** -> **Additional Dependencies**.

#### Step 5: Build and Run the Executable

1. In the top toolbar, choose **Release** (for a clean standalone build) or **Debug** (for debugging), and keep the platform set to **Win32** (`x86`).

2. Press **F7** (or go to **Build** -> **Build Solution**) to compile.

3. Check the **Output** window at the bottom of Visual Studio to make sure the build finishes with **0 error(s)**.

4. Once built, your `.exe` file will be located inside your project's `Debug\` or `Release\` subfolder.

5. Press **Ctrl + F5** (or **Debug** -> **Start Without Debugging**) to launch the application directly from Visual Studio.

#### Common Beginner Pitfalls & Quick Fixes

* **Linker errors (`unresolved external symbol SCard...` or `InternetOpenA`):** Confirm that `winscard.lib` and `wininet.lib` are linked and that your target platform is **Win32** (`x86`).

* **String or text issues at compile time:** Double-check that **Character Set** is set to **Use Multi-Byte Character Set**.

* **No smart card reader detected at runtime:** Make sure the Windows **Smart Card** service (`SCardSvr`) is running, the reader driver is installed, and a card is properly inserted before clicking **Connexion Carte** / **Auto Complet**.

## Live Testnet4 Execution Log (`slot=00`, `EN`)

Below is a live end-to-end execution trace on Bitcoin Testnet4 using `slot=00` with the interface switched to `EN`, covering PC/SC connection, PIN verification, public key retrieval, UTXO lookup, BIP143 SegWit signing, and transaction broadcast (`txid: a1ae318762b6242c3421e4621a1eaf35623d800c4ec9d687d7fe9b28110d754d`):

```text
[VEXRIUM SCOS v2.3] -- Journal de Communication Live & Debug --
[UI] Slot selectionnable (00..0F) | 'Auto Complet' ou 'Connexion Carte' lance le cycle
[UI] Selected language: EN
[GENERAL] Starting full automatic workflow on slot=00...
[PC/SC] Connecting to reader: SCM Microsystems Inc. SCR3340 ExpressCard Reader 0
[SUCCESS] Card connected! (Protocol T=0)
< [ATR] 3B 17 96 1F 94 65 B8 AC F9 BD
> [SEND] 00 20 00 00 04 32 33 32 33
< [RESP] 90 00
< [RESP] PIN Status: 90 00
> [GET PUBKEY slot=00] 00 84 06 00 00
> [SEND] 00 84 06 00 00
< [RESP] 61 43
> [AUTO GET RESPONSE] 00 C0 00 00 43
> [SEND] 00 C0 00 00 43
< [RESP] 00 41 04 54 D2 D8 54 4F 09 12 4A AC 67 03 C4 76 D7 FC 74 53 A8 98 5E 71 81 A6 CB B8 37 38 B6 C5 B5 A1 80 7D 53 20 43 4A FD 99 9F 36 D5 FB 5F 88 9E 0E 48 14 9C 80 53 6A 6B 68 13 9A 2B 33 C8 D8 30 41 64 90 00
[SUCCESS slot=00] Public key read (65 bytes): 0454D2D8544F09124AAC6703C476D7FC7453A8985E7181A6CBB83738B6C5B5A1807D5320434AFD999F36D5FB5F889E0E48149C80536A6B68139A2B33C8D8304164
[DBG KEY slot=00] Comp33=0254D2D8544F09124AAC6703C476D7FC7453A8985E7181A6CBB83738B6C5B5A180 | HASH160=B67C9A220E9FE7DD97C9BC567919FDAF307E7CCF
[AUTO ADDR slot=00] P2WPKH (tb): tb1qke7f5gswnlnam97fh3t8jx0a4uc8ulx0q9ur2s
> [HTTPS GET] mempool.space/testnet4/api/address/tb1qke7f5gswnlnam97fh3t8jx0a4uc8ulx0q9ur2s/utxo
[UTXO] Response (128 bytes): [{"txid":"d072b9a48e9ccd35673a7d3eba01009c02b448d5f57fd37661b0430f1c6177ba","vout":0,"status":{"confirmed":false},"value":4000}]
[AUTO UTXO] 1 UTXO(s) found -> selecting highest: d072b9a48e9ccd35673a7d3eba01009c02b448d5f57fd37661b0430f1c6177ba:0 (4000 sats)
[AUTO IN/OUT] Destination = tb1qke7f5gswnlnam97fh3t8jx0a4uc8ulx0q9ur2s
[AUTO IN/OUT] Adjusted amount = 3500 sats (UTXO 4000 - Fee 500)
[AUTO IN/OUT slot=00] UTXO detected -> launching automatic APDU signing.
[TX PLAN slot=00] Input=4000 sats | Send=3500 sats | Fee=500 sats | Change=0 sats (none)
[AUTO SIGHASH BIP143 slot=00] 07D085C9F3321E18A2F1ACAA521CE77E2FC3F5A0ECDB723D18F6D593CF621459
[SIGN slot=00] Sending 32B digest (00 80 00 00 20)...
> [SEND] 00 80 00 00 20 07 D0 85 C9 F3 32 1E 18 A2 F1 AC AA 52 1C E7 7E 2F C3 F5 A0 EC DB 72 3D 18 F6 D5 93 CF 62 14 59
< [RESP] 64 48
> [AUTO-CHUNK #1 slot=00] 00 86 00 00 48
> [SEND] 00 86 00 00 48
< [RESP] 00 46 30 44 02 20 76 AB 77 FA 21 BE 3C BE 5A 69 5A 1D 6B F7 0C 64 56 BE D9 F1 9A B9 CD 80 D7 2C 5B 5D 57 56 42 EB 02 20 2F 22 2E C4 04 B4 F6 B4 96 47 FD 77 44 D8 13 84 79 58 F0 26 E6 0B 3F 34 A1 B1 42 C9 3E 83 1A 25 90 00
[DBG SIG BUFFER slot=00] 72 bytes: 00463044022076AB77FA21BE3CBE5A695A1D6BF70C6456BED9F19AB9CD80D72C5B5D575642EB02202F222EC404B4F6B49647FD7744D813847958F026E60B3F34A1B142C93E831A25
[DBG SIG OK slot=00] Valid DER: tag=30 len=44 (70 bytes)
[EXTRACTED SIGNATURE slot=00] 70 bytes (without SW 90 00)
[SIG DER HEX slot=00] 3044022076AB77FA21BE3CBE5A695A1D6BF70C6456BED9F19AB9CD80D72C5B5D575642EB02202F222EC404B4F6B49647FD7744D813847958F026E60B3F34A1B142C93E831A25
[RAW SEGWIT TX HEX slot=00] 02000000000101BA77611C0F43B06176D37FF5D548B4029C0001BA3E7D3A6735CD9C8EA4B972D00000000000FDFFFFFF01AC0D000000000000160014B67C9A220E9FE7DD97C9BC567919FDAF307E7CCF02473044022076AB77FA21BE3CBE5A695A1D6BF70C6456BED9F19AB9CD80D72C5B5D575642EB02202F222EC404B4F6B49647FD7744D813847958F026E60B3F34A1B142C93E831A2501210254D2D8544F09124AAC6703C476D7FC7453A8985E7181A6CBB83738B6C5B5A18000000000
> [HTTPS POST] mempool.space/testnet4/api/tx
[BROADCAST RESPONSE] a1ae318762b6242c3421e4621a1eaf35623d800c4ec9d687d7fe9b28110d754d
[SUCCESS slot=00] APDU sequence completed.
```

## Disclaimer & Security Notes

* **Testnet First:** Designed and tested primarily against Bitcoin **Testnet4** (`https://mempool.space/testnet4/api/tx`). Always double-check network profile, node URL, fee, and destination before using real funds on Mainnet.

* **Credentials in UI:** Default PIN/PUK values shown in the UI fields are for convenient testing—avoid storing sensitive production credentials in screenshots or public commits.

* **Publishing Binaries:** When uploading `faucet_2.jpg` alongside `main.cpp` and your `.exe`, make sure no sensitive card data or personal details appear in the log output inside the screenshot.