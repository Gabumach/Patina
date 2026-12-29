// The page's texts, from Chrome 5's own list (generated_resources.grd).
const TEXTS = {
  DETAILS_BAD_SSL_CLIENT_AUTH_CERT:
      "Bad SSL client authentication certificate.",
  DETAILS_CONNECT_FAILED:
      "The attempt to connect to the server failed.",
  DETAILS_DISCONNECTED:
      "The Internet connection has been lost.",
  DETAILS_FILE_NOT_FOUND:
      "The file or directory could not be found.",
  DETAILS_HEADING:
      "Below is the original error message",
  DETAILS_LINK:
      "More information on this error",
  DETAILS_NAME_NOT_RESOLVED:
      "The server could not be found.",
  DETAILS_SSL_PROTOCOL_ERROR:
      "SSL protocol error.",
  DETAILS_TEMPLATE:
      "Error $1 ($2): $3",
  DETAILS_TIMED_OUT:
      "The operation timed out.",
  DETAILS_TOO_MANY_REDIRECTS:
      "There were too many redirects.",
  DETAILS_UNKNOWN:
      "Unknown error.",
  HEADING_BAD_SSL_CLIENT_AUTH_CERT:
      "Certificate-based authentication failed.",
  HEADING_NOT_AVAILABLE:
      "This webpage is not available.",
  HEADING_NOT_FOUND:
      "This webpage is not found.",
  HEADING_SSL_PROTOCOL_ERROR:
      "SSL connection error.",
  HEADING_TOO_MANY_REDIRECTS:
      "This webpage has a redirect loop.",
  HTTP_POST_WARNING:
      "This web page requires data that you entered earlier in order to be properly displayed. You can send this data again, but by doing so you will repeat any action this page previously performed. Press Reload to resend that data and display this page.",
  HTTP_POST_WARNING_TITLE:
      "Confirm Form Resubmission",
  SUGGESTION_HEADING:
      "Here are some suggestions:",
  SUGGESTION_HOMEPAGE:
      "Go to the home page of the site:",
  SUGGESTION_LEARNMORE:
      "<a href=\"{learnMoreUrl}\">Learn more</a> about this problem.",
  SUGGESTION_RELOAD:
      "<a href=\"#\" data-do=\"reload\">Reload</a> this web page later.",
  SUMMARY_BAD_SSL_CLIENT_AUTH_CERT:
      "This server requires a certificate for authentication, and didn't accept the one sent by the browser. Your certificate may have expired, or the server may not trust its issuer. You can try again with a different certificate, if you have one, or you may have to obtain a valid certificate from elsewhere.",
  SUMMARY_NOT_AVAILABLE:
      "The webpage at <strong>{failedUrl}</strong> might be temporarily down or it may have moved permanently to a new web address.",
  SUMMARY_NOT_FOUND:
      "No webpage was found for the web address: <strong>{failedUrl}</strong>",
  SUMMARY_SSL_PROTOCOL_ERROR:
      "Unable to make a secure connection to the server. This may be a problem with the server, or it may be requiring a client authentication certificate that you don't have.",
  SUMMARY_TOO_MANY_REDIRECTS:
      "The webpage at <strong>{failedUrl}</strong> has resulted in too many redirects. Clearing your cookies for this site or allowing third-party cookies may fix the problem. If not, it is possibly a server configuration issue and not a problem with your computer.",
  TITLE_LOAD_FAILED:
      "$1 failed to load",
  TITLE_NOT_AVAILABLE:
      "$1 is not available",
  TITLE_NOT_FOUND:
      "$1 is not found",
};
T.all(TEXTS);
