// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// What an embedder that knows nothing about Pepper answers. None of this is
// about Flash, which has its own rules for sockets and files.

#include "content/public/browser/browser_ppapi_host.h"
#include "content/public/browser/content_browser_client.h"
#include "content/public/common/socket_permission_request.h"

namespace content {

BrowserPpapiHost* ContentBrowserClient::GetExternalBrowserPpapiHost(
    int render_process_id) {
  return nullptr;
}

bool ContentBrowserClient::AllowPepperSocketAPI(
    BrowserContext* browser_context,
    const GURL& url,
    bool private_api,
    const SocketPermissionRequest* params) {
  return false;
}

bool ContentBrowserClient::IsPluginAllowedToCallRequestOSFileHandle(
    BrowserContext* browser_context,
    const GURL& url) {
  return false;
}

bool ContentBrowserClient::IsPluginAllowedToUseDevChannelAPIs(
    BrowserContext* browser_context,
    const GURL& url) {
  return false;
}

}  // namespace content
