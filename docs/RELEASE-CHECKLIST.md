# 2.0.0 Release Checklist

1. Confirm the target Skyrim runtime, matching SKSE, Address Library, and loaded SKSE Menu Framework DLL fixed version.
2. Perform a clean Release configure and build with the locked vcpkg dependencies.
3. Compile all four current Papyrus sources with the official compiler and exact import order for the 1.5.97, 1.6.1170, and 1.7.104 setups. Ship only fresh PEX files proven to match the current PSC inputs. Require canonical zero timestamp and `Whereabouts` user/computer metadata with `tools/normalize-pex-metadata.ps1 -ValidateOnly`; do not require byte-identical payloads across independent compiler runs because Bethesda's compiler renumbers internal temporary symbols.
4. Generate and validate `Whereabouts.esp` independently with the typed plugin builder; do not supply an original/template plugin.
5. Run the Release tests with the exact installed SMF 3.14.0.0 DLL, then run the framework validator separately against exact installed AMF 1.8.4.0 and any available AMF 2.x test binary; each must pass the same derived export surface and provider-specific version gate.
6. Run the full in-game matrix in `TESTING.md` on Skyrim 1.5.97, 1.6.1170, and 1.7.104, including all Search content/order choices, configurable live/full limits, fresh-save location indexing, mixed and dedicated location search, compact/detailed Location rows, every Location Copy choice, interior/exterior/custom-cell travel, save/reload, marker visibility, commands, whole-row interaction, table sorting/resizing/reordering, EditorID search, typo suggestions, frame-paced More Informative Console repainting, translated death notifications, and prepared/unprepared removal cases.
7. Run `tools/stage-release.ps1 -CreateArchives` with the standard DLL and the experimental VR DLL so Main and VR-Untested are created together.
8. Run `tools/validate-release.ps1 -RequireArchives -MenuFrameworkDll "path\to\SKSEMenuFramework.dll"`, then run `tools/validate-smf-binary.ps1` against `!ApocryphaMenuFramework.dll` as the alternative-provider gate.
9. Run `tools/stage-github-source.ps1` and `tools/validate-github-source.ps1` separately. Confirm the public source manifest includes the API documentation, worksheet generator, and translator worksheet while rejecting internal project material and generated output. Confirm Main matches its explicit deployable allowlist and contains all nine translation resources.
10. Run the Skyrim ship gate against the final main archive.
11. Record final archive hashes and label the output a test candidate until all advertised runtime matrices pass.
12. Test the same universal DLL on the exact 1.5.97/SKSE 2.0.20/legacy Address Library/BEES, 1.6.1170/SKSE 2.2.6/Address Library v12, and 1.7.104/SKSE 2.3.1/Address Library v13 environments before advertising those runtimes.
13. Publish the single merged Main archive only after the applicable runtime gates pass. Publish source through the GitHub repository and version tag; never create or attach a Source ZIP.

## Publishing the same ZIPs to Nexus Mods

1. Put an API key from a Whereabouts Nexus mod team member in the repository's Actions secret named NEXUSMODS_API_KEY.
2. Attach Whereabouts-VERSION-Main.zip and Whereabouts-VERSION-VR-Untested.zip to the GitHub release draft. Compare the uploaded SHA-256 digests with the hashes from the local validation report. Put the public changelog in the release body.
3. Publish the stable vMAJOR.MINOR.PATCH release after in-game acceptance. The Nexus workflow verifies the GitHub assets and updates the existing Main and Miscellaneous VR file entries. Main archives the previous version, carries forward its file requirement ranges, and updates the mod-page version and changelog.
4. Check both workflow jobs and the Nexus Files tab. For an existing stable release, run the workflow manually with its tag and leave dry_run enabled to verify the assets and compare the previous and current Main requirements. Disable dry_run to upload any missing file version and restore missing Main requirement ranges when the current ranges match or are a subset of the previous ones. Review any different ranges shown in the Compare Main file requirements log. If Main uploaded but its changelog failed, check the Nexus changelog separately before retrying.
5. To move an already superseded Main file that remains visible in the Main section, set its category to Old version in Nexus Manage Files. Check it still appears under Old files.
