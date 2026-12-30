// Copyright 2016 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Brand-specific types and constants for Chromium.

#ifndef CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_
#define CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_

#include <array>

#include "chrome/app/chrome_dll_resource.h"
#include "chrome/common/chrome_icon_resources_win.h"
#include "chrome/install_static/install_constants.h"

namespace install_static {

// The brand-specific company name to be included as a component of the install
// and user data directory paths. May be empty if no such dir is to be used.
inline constexpr wchar_t kCompanyPathName[] = L"";

// Classic: a name, folder and numbers of its own, so that it can be installed
// next to a normal Chromium and neither touches the other.

// The brand-specific product name to be included as a component of the install
// and user data directory paths.
inline constexpr wchar_t kProductPathName[] = L"Patina";

// The brand-specific safe browsing client name.
inline constexpr char kSafeBrowsingName[] = "chromium";

// Note: This list of indices must be kept in sync with the brand-specific
// resource strings in chrome/installer/util/prebuild/create_string_rc.
enum InstallConstantIndex {
  CHROMIUM_INDEX,
  NUM_INSTALL_MODES,
};

inline constexpr auto kOldTracingServiceIids = std::to_array<IID>({
    // Replaced in 2026-09. Delete after 2028-09.
    // {A3FD580A-FFD4-4075-9174-75D0B199D3CB}
    {0xa3fd580a,
     0xffd4,
     0x4075,
     {0x91, 0x74, 0x75, 0xd0, 0xb1, 0x99, 0xd3, 0xcb}},
});

inline constexpr auto kInstallModes = std::to_array<InstallConstants>({
    // The primary (and only) install mode for Chromium.
    {
        .size = sizeof(InstallConstants),
        .index = CHROMIUM_INDEX,  // The one and only mode for Chromium.
        .install_switch =
            "",  // No install switch for the primary install mode.
        .install_suffix =
            L"",  // Empty install_suffix for the primary install mode.
        .logo_suffix = L"",  // No logo suffix for the primary install mode.
        .app_guid =
            L"",  // Empty app_guid since no integration with Google Update.
        .base_app_name = L"Patina",            // A distinct base_app_name.
        .base_app_id = L"Patina",              // A distinct base_app_id.
        .browser_prog_id_prefix = L"PatinaHTM",   // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Patina HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "patina",
        .pdf_prog_id_prefix = L"PatinaPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Patina PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{45E3FCB3-03FD-4683-AB52-2A9AC8710961}",  // Active Setup
                                                        // GUID.
        .legacy_command_execute_clsid =
            L"{62837715-E4C7-42E1-9196-0BD050B48510}",  // CommandExecuteImpl
                                                        // CLSID.
        .toast_activator_clsid = {0x9F1A80BC,
                                  0xF6B3,
                                  0x4E4A,
                                  {0xA4, 0x4D, 0x2E, 0x08, 0x77, 0x17, 0x36,
                                   0x55}},  // Toast Activator CLSID.
        .elevator_clsid = {0x6897D1B9,
                           0x85E8,
                           0x4B21,
                           {0x90, 0xB0, 0x4F, 0x15, 0x01, 0x50, 0x78,
                            0x1E}},  // Elevator CLSID.
        .elevator_iid = {0xbb19a0e5,
                         0xc6,
                         0x4966,
                         {0x94, 0xb2, 0x5a, 0xfe, 0xc6, 0xfe, 0xd9,
                          0x3a}},  // IElevator IID and TypeLib
        // {BB19A0E5-00C6-4966-94B2-5AFEC6FED93A}.
        .old_elevator_iids = {},
        .tracing_service_clsid = {0xF5A17679,
                                  0xF956,
                                  0x4523,
                                  {0x95, 0x9D, 0xCC, 0x66, 0xED, 0xD1, 0xCB,
                                   0xAF}},  // SystemTraceSession CLSID.
        .tracing_service_iid = {0xe0b03e2d,
                                0x7682,
                                0x4d83,
                                {0xb9, 0xff, 0x45, 0x74, 0xaf, 0x72, 0x05,
                                 0x00}},  // ISystemTraceSessionChromium IID and
                                          // TypeLib
        .old_tracing_service_iids = kOldTracingServiceIids,
        .default_channel_name =
            L"",  // Empty default channel name since no update integration.
        .channel_strategy = ChannelStrategy::UNSUPPORTED,
        .supports_system_level = false,  // Classic: only for one user, no admin.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_MAINFRAME,  // App icon resource id.
        .html_doc_icon_resource_index =
            icon_resources::kHtmlDocIndex,  // HTML doc icon resource index.
        .pdf_doc_icon_resource_index =
            icon_resources::kPDFDocIndex,  // PDF doc icon resource index.
        .sandbox_sid_prefix =
            L"S-1-15-2-3738623198-3622745212-3732403192-"
            L"3691160166-1507948329-1804558002-",  // App container sid prefix
                                                     // for sandbox.
    },
});

}  // namespace install_static

#endif  // CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_
