// The page's texts, from Chrome 25's own list (generated_resources.grd).
const TEXTS = {
  DETAILS_ADDRESS_UNREACHABLE:
      "Unable to reach the server.",
  DETAILS_BAD_GATEWAY:
      "The gateway or proxy server received an invalid response from an upstream server.",
  DETAILS_BAD_SSL_CLIENT_AUTH_CERT:
      "Bad SSL client authentication certificate.",
  DETAILS_BLOCKED:
      "Requests to the server have been blocked by an extension.",
  DETAILS_CACHE_MISS:
      "The requested entry was not found in the cache.",
  DETAILS_CACHE_READ_FAILURE:
      "Error reading data from cache.",
  DETAILS_CONNECTION_CLOSED:
      "The server unexpectedly closed the connection.",
  DETAILS_CONNECTION_FAILED:
      "The attempt to connect to the server failed.",
  DETAILS_CONNECTION_REFUSED:
      "The server refused the connection.",
  DETAILS_CONNECTION_RESET:
      "The connection was reset.",
  DETAILS_EMPTY_RESPONSE:
      "The server closed the connection without sending any data.",
  DETAILS_FILE_ACCESS_DENIED:
      "Unable to access the file.",
  DETAILS_FILE_NOT_FOUND:
      "The file or directory could not be found.",
  DETAILS_FORBIDDEN:
      "The server refused to fulfill the request.",
  DETAILS_GATEWAY_TIMEOUT:
      "The gateway or proxy server timed out while waiting for a response from an upstream server.",
  DETAILS_GONE:
      "The requested resource no longer exists, and there is no forwarding address. This is expected to be a permanent condition.",
  DETAILS_HTTP_VERSION_NOT_SUPPORTED:
      "The server does not support the HTTP version used in the request.",
  DETAILS_INTERNAL_SERVER_ERROR:
      "An unexpected condition was encountered while the server was attempting to fulfill the request.",
  DETAILS_INTERNET_DISCONNECTED:
      "The Internet connection has been lost.",
  DETAILS_NAME_NOT_RESOLVED:
      "Unable to resolve the server's DNS address.",
  DETAILS_NETWORK_ACCESS_DENIED:
      "Unable to access the network.",
  DETAILS_NETWORK_IO_SUSPENDED:
      "Network IO suspended.",
  DETAILS_NOT_IMPLEMENTED:
      "The server does not support the functionality required to fulfill the request.",
  DETAILS_PINNING_FAILURE:
      "The server's certificate appears to be a forgery.",
  DETAILS_PROXY_CONNECTION_FAILED:
      "Proxy server connection failed.",
  DETAILS_RESPONSE_HEADERS_MULTIPLE_CONTENT_DISPOSITION:
      "Multiple distinct Content-Disposition headers received. This is disallowed to protect against HTTP response splitting attacks.",
  DETAILS_RESPONSE_HEADERS_MULTIPLE_CONTENT_LENGTH:
      "Multiple distinct Content-Length headers received. This is disallowed to protect against HTTP response splitting attacks.",
  DETAILS_RESPONSE_HEADERS_MULTIPLE_LOCATION:
      "Multiple distinct Location headers received. This is disallowed to protect against HTTP response splitting attacks.",
  DETAILS_SERVICE_UNAVAILABLE:
      "The server is currently unable to handle the request. This code indicates this is a temporary condition, and the server will be up again after a delay.",
  DETAILS_SSL_PROTOCOL_ERROR:
      "SSL protocol error.",
  DETAILS_SSL_UNSAFE_NEGOTIATION:
      "The SSL renegotiation extension was missing from the secure handshake. For some sites, which are known to support the renegotiation extension, Chrome requires a more secure handshake to prevent a class of known attacks. The omission of this extension suggests that your connection was intercepted and manipulated in transit.",
  DETAILS_TEMPLATE:
      "Error $1 ($2): $3",
  DETAILS_TEMPORARILY_THROTTLED:
      "Extension requests to this URL have been temporarily throttled.",
  DETAILS_TIMED_OUT:
      "The operation timed out.",
  DETAILS_TOO_MANY_REDIRECTS:
      "There were too many redirects.",
  DETAILS_UNKNOWN:
      "Unknown error.",
  HEADING_ACCESS_DENIED:
      "Access to the webpage was denied",
  HEADING_BAD_SSL_CLIENT_AUTH_CERT:
      "Certificate-based authentication failed",
  HEADING_BLOCKED:
      "This webpage was blocked by an extension",
  HEADING_CACHE_MISS:
      "Cache miss",
  HEADING_CACHE_READ_FAILURE:
      "Cache read error",
  HEADING_DUPLICATE_HEADERS:
      "Duplicate headers received from server",
  HEADING_EMPTY_RESPONSE:
      "No data received",
  HEADING_FILE_ACCESS_DENIED:
      "Access to the file was denied",
  HEADING_HTTP_SERVER_ERROR:
      "Server error",
  HEADING_INTERNET_DISCONNECTED:
      "Unable to connect to the Internet",
  HEADING_NETWORK_ACCESS_DENIED:
      "Unable to access the network",
  HEADING_NETWORK_IO_SUSPENDED:
      "Network access suspended",
  HEADING_NOT_AVAILABLE:
      "This webpage is not available",
  HEADING_NOT_FOUND:
      "This webpage is not found",
  HEADING_PINNING_FAILURE:
      "Incorrect certificate for host.",
  HEADING_PROXY_CONNECTION_FAILED:
      "Unable to connect to the proxy server",
  HEADING_SSL_PROTOCOL_ERROR:
      "SSL connection error",
  HEADING_TOO_MANY_REDIRECTS:
      "This webpage has a redirect loop",
  HEADING_WEAK_SERVER_EPHEMERAL_DH_KEY:
      "Server has a weak ephemeral Diffie-Hellman public key",
  HTTP_DETAILS_TEMPLATE:
      "HTTP Error $1 ($2): $3",
  HTTP_POST_WARNING:
      "This webpage requires data that you entered earlier in order to be properly displayed. You can send this data again, but by doing so you will repeat any action this page previously performed. Press Reload to resend that data and display this page.",
  HTTP_POST_WARNING_TITLE:
      "Confirm Form Resubmission",
  SUGGESTION_CHECK_CONNECTION:
      "Check your Internet connection. Restart any router, modem, or other network devices you may be using.",
  SUGGESTION_DISABLE_EXTENSION:
      "Disable your extensions and then <a href=\"#\" data-do=\"reload\">reload</a> this webpage.",
  SUGGESTION_DNS_CONFIG:
      "Check your DNS settings. Contact your network administrator if you're not sure what this means.",
  SUGGESTION_FIREWALL_CONFIG:
      "Add {productName} as a permitted program in your firewall's or antivirus software's settings. If it is already a permitted program, try deleting it from the list of permitted programs and adding it again.",
  SUGGESTION_HEADING:
      "Here are some suggestions:",
  SUGGESTION_HOMEPAGE:
      "Go to the home page of the site:",
  SUGGESTION_LEARNMORE:
      "<a href=\"{learnMoreUrl}\">Learn more</a> about this problem.",
  SUGGESTION_NETWORK_PREDICTION:
      "Try disabling network prediction by following these steps: Go to <strong> the {productName} menu > {settingsTitle} > {advancedTitle} </strong> and deselect \"{noNetworkPredictionTitle}.\" If this does not resolve the issue, we recommend selecting this option again for improved performance.",
  SUGGESTION_PROXY_CONFIG:
      "If you use a proxy server, check your proxy settings or contact your network administrator to make sure the proxy server is working. If you don't believe you should be using a proxy server, adjust your proxy settings: $1",
  SUGGESTION_PROXY_DISABLE_PLATFORM:
      "Go to <strong> the {productName} menu > {settingsTitle} > {systemTitle} > {proxyTitle} > LAN Settings </strong> and deselect the \"Use a proxy server for your LAN\" checkbox.",
  SUGGESTION_RELOAD:
      "<a href=\"#\" data-do=\"reload\">Reload</a> this webpage later.",
  SUMMARY_ADDRESS_UNREACHABLE:
      "{productName} cannot reach the website. This is typically caused by network issues, but can also be the result of a misconfigured firewall or proxy server.",
  SUMMARY_BAD_GATEWAY:
      "An invalid response was received while attempting to load <strong>{failedUrl}</strong>. The server may be down for maintenance or configured incorrectly.",
  SUMMARY_BAD_SSL_CLIENT_AUTH_CERT:
      "This server requires a certificate for authentication, and didn't accept the one sent by the browser. Your certificate may have expired, or the server may not trust its issuer. You can try again with a different certificate, if you have one, or you may have to obtain a valid certificate from elsewhere.",
  SUMMARY_BLOCKED:
      "A third-party extension has blocked access to this webpage.",
  SUMMARY_CACHE_MISS:
      "The webpage was not found in the cache. Certain resources can only be safely loaded from the cache, such as pages generated from submitted data. <br /><br /> This error can also be caused by cache corruption due to an improper shutdown. <br /><br /> If the problem persists, try clearing the cache.",
  SUMMARY_CACHE_READ_FAILURE:
      "To speed up webpages, {productName} temporarily saves downloaded files to disk. When {productName} is not shut down properly, these files can become corrupted, resulting in this error. Reloading the page should resolve this issue, and shutting down properly should prevent it from happening in the future. <br /><br /> If the problem persists, try clearing the cache. In some cases, this can also be a symptom of hardware starting to fail.",
  SUMMARY_CONNECTION_REFUSED:
      "{productName}'s connection attempt to <strong>{hostName}</strong> was rejected. The website may be down, or your network may not be properly configured.",
  SUMMARY_CONNECTION_RESET:
      "The connection to <strong>{hostName}</strong> was interrupted.",
  SUMMARY_DUPLICATE_HEADERS:
      "The response from the server contained duplicate headers. This problem is generally the result of a misconfigured website or proxy. Only the website or proxy administrator can fix this issue.",
  SUMMARY_EMPTY_RESPONSE:
      "Unable to load the webpage because the server sent no data.",
  SUMMARY_FILE_ACCESS_DENIED:
      "The file at <strong>{failedUrl}</strong> is not readable. It may have been removed, moved, or file permissions may be preventing access.",
  SUMMARY_FORBIDDEN:
      "You are not authorized to access the webpage at <strong>{failedUrl}</strong>. You may need to sign in.",
  SUMMARY_GATEWAY_TIMEOUT:
      "The server for <strong>{failedUrl}</strong> took too long to respond. It may be overloaded.",
  SUMMARY_GONE:
      "The webpage at <strong>{failedUrl}</strong> no longer exists.",
  SUMMARY_INTERNAL_SERVER_ERROR:
      "The website encountered an error while retrieving <strong>{failedUrl}</strong>. It may be down for maintenance or configured incorrectly.",
  SUMMARY_INTERNET_DISCONNECTED:
      "{productName} can't display the webpage because your computer isn't connected to the Internet.",
  SUMMARY_INTERNET_DISCONNECTED_INSTRUCTIONS_TEMPLATE:
      "$1 <br /><br /> You can try to diagnose the problem by taking the following steps: <br /><br /> $2",
  SUMMARY_INTERNET_DISCONNECTED_PLATFORM:
      "Go to <strong> Start > Control Panel > Network and Internet > Network and Sharing Center > Troubleshoot Problems (at the bottom) > Internet Connections. </strong>",
  SUMMARY_INTERNET_DISCONNECTED_PLATFORM_VISTA:
      "Go to <strong> Start > Control Panel > Network Connections > New Connection Wizard </strong> to test your connection.",
  SUMMARY_INTERNET_DISCONNECTED_PLATFORM_XP:
      "Click <strong>Start</strong>, click <strong>Run</strong>, type <strong>%windir%\\network diagnostic\\xpnetdiag.exe</strong>, and then click <strong>OK</strong>.",
  SUMMARY_NAME_NOT_RESOLVED:
      "The server at <strong>{hostName}</strong> can't be found, because the DNS lookup failed. DNS is the network service that translates a website's name to its Internet address. This error is most often caused by having no connection to the Internet or a misconfigured network. It can also be caused by an unresponsive DNS server or a firewall preventing {productName} from accessing the network.",
  SUMMARY_NETWORK_ACCESS_DENIED:
      "{productName} is having trouble accessing the network. <br /><br /> This may be because your firewall or antivirus software wrongly thinks {productName} is an intruder on your computer and is blocking it from connecting to the Internet.",
  SUMMARY_NETWORK_IO_SUSPENDED:
      "Unable to load the webpage because your computer entered sleep or hibernate mode. When this happens, network connections are shut down and new network requests fail. Reloading the page should resolve this.",
  SUMMARY_NOT_AVAILABLE:
      "The webpage at <strong>{failedUrl}</strong> might be temporarily down or it may have moved permanently to a new web address.",
  SUMMARY_NOT_FOUND:
      "No webpage was found for the web address: <strong>{failedUrl}</strong>",
  SUMMARY_PINNING_FAILURE:
      "The server presented a certificate that doesn't match built-in expectations. These expectations are included for certain, high-security websites in order to protect you.",
  SUMMARY_PROXY_CONNECTION_FAILED:
      "A proxy server is a server that acts as an intermediary between your computer and other servers. Right now, your system is configured to use a proxy, but {productName} can't connect to it.",
  SUMMARY_SERVICE_UNAVAILABLE:
      "The webpage at <strong>{failedUrl}</strong> is currently unavailable. It may be overloaded or down for maintenance.",
  SUMMARY_SSL_PROTOCOL_ERROR:
      "Unable to make a secure connection to the server. This may be a problem with the server, or it may be requiring a client authentication certificate that you don't have.",
  SUMMARY_TEMPORARILY_THROTTLED:
      "It is likely that the server hosting the webpage has been overloaded or encountered an error. In order to avoid letting extensions cause too much traffic and making the situation worse, {productName} has temporarily stopped allowing requests by extensions to this URL. <br /><br /> If you think this behavior is undesirable, for example, you are debugging your own website, please visit <strong>http://dev.chromium.org/throttling</strong>, where you can find more information including how to disable the feature.",
  SUMMARY_TIMED_OUT:
      "{productName} could not load the webpage because <strong>{hostName}</strong> took too long to respond. The website may be down, or you may be experiencing issues with your Internet connection.",
  SUMMARY_TOO_MANY_REDIRECTS:
      "The webpage at <strong>{failedUrl}</strong> has resulted in too many redirects. Clearing your cookies for this site or allowing third-party cookies may fix the problem. If not, it is possibly a server configuration issue and not a problem with your computer.",
  SUMMARY_WEAK_SERVER_EPHEMERAL_DH_KEY:
      "This error can occur when connecting to a secure (HTTPS) server. It means that the server is trying to set up a secure connection but, due to a disastrous misconfiguration, the connection wouldn't be secure at all! <br /><br /> In this case the server needs to be fixed. {productName} won't use insecure connections in order to protect your privacy.",
  SUMMARY_WEBSITE_CANNOT_HANDLE:
      "The website is unable to handle the request for <strong>{failedUrl}</strong>.",
  TITLE_ACCESS_DENIED:
      "Access to $1 denied.",
  TITLE_BLOCKED:
      "$1 was blocked",
  TITLE_LOAD_FAILED:
      "$1 failed to load",
  TITLE_NOT_AVAILABLE:
      "$1 is not available",
  TITLE_NOT_FOUND:
      "$1 is not found",
};
T.all(TEXTS);
