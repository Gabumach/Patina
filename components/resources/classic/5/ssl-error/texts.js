// The page's texts, from Chrome 5's own list (generated_resources.grd).
const TEXTS = {
  AUTHORITY_INVALID_DETAILS:
      "You attempted to reach <strong>$1</strong>, but the server presented a certificate issued by an entity that is not trusted by your computer's operating system. This may mean that the server has generated its own security credentials, which {productName} cannot rely on for identity information, or an attacker may be trying to intercept your communications. You should not proceed, <strong>especially</strong> if you have never seen this warning before for this site.",
  AUTHORITY_INVALID_EXTRA_INFO_2:
      "In this case, the certificate has not been verified by a third party that your computer trusts. Anyone can create a certificate claiming to be whatever website they choose, which is why it must be verified by a trusted third party. Without that verification, the identity information in the certificate is meaningless. It is therefore not possible to verify that you are communicating with <strong>$1</strong> instead of an attacker who generated his own certificate claiming to be <strong>$2</strong>. You should not proceed past this point.",
  AUTHORITY_INVALID_EXTRA_INFO_3:
      "If, however, you work in an organization that generates its own certificates, and you are trying to connect to an internal website of that organization using such a certificate, you may be able to solve this problem securely. You can import your organization's root certificate as a \"root certificate\", and then certificates issued or verified by your organization will be trusted and you will not see this error next time you try to connect to an internal website. Contact your organization's help staff for assistance in adding a new root certificate to your computer.",
  AUTHORITY_INVALID_TITLE:
      "The site's security certificate is not trusted!",
  COMMON_NAME_INVALID_DETAILS:
      "You attempted to reach <strong>$1</strong>, but instead you actually reached a server identifying itself as <strong>$2</strong>. This may be caused by a misconfiguration on the server or by something more serious. An attacker on your network could be trying to get you to visit a fake (and potentially harmful) version of <strong>$3</strong>. You should not proceed.",
  COMMON_NAME_INVALID_EXTRA_INFO_2:
      "In this case, the address listed in the certificate does not match the address of the website your browser tried to go to. One possible reason for this is that your communications are being intercepted by an attacker who is presenting a certificate for a different website, which would cause a mismatch. Another possible reason is that the server is set up to return the same certificate for multiple websites, including the one you are attempting to visit, even though that certificate is not valid for all of those websites. {productName} can say for sure that you reached <strong>$1</strong>, but cannot verify that that is the same site as <strong>$2</strong> which you intended to reach. If you proceed, {productName} will not check for any further name mismatches. In general, it is best not to proceed past this point.",
  COMMON_NAME_INVALID_TITLE:
      "This is probably not the site you are looking for!",
  CONTAINS_ERRORS_DETAILS:
      "You attempted to reach <strong>$1</strong>, but the certificate that the server presented contains errors. {productName} cannot use a certificate with errors and cannot validate the identity of the site that you have attempted to connect to. Your connection is not secure and you should not proceed.",
  CONTAINS_ERRORS_EXTRA_INFO_2:
      "In this case, the certificate presented to your browser has errors and cannot be understood. This may mean that we cannot understand the identity information within the certificate, or certain other information in the certificate used to secure the connection. You should not proceed.",
  CONTAINS_ERRORS_TITLE:
      "The server's security certificate has errors!",
  EXPIRED_DETAILS:
      "You attempted to reach <strong>$1</strong>, but the server presented an expired certificate. No information is available to indicate whether that certificate has been compromised since its expiration. This means {productName} cannot guarantee that you are communicating with <strong>$2</strong> and not an attacker. You should not proceed.",
  EXPIRED_DETAILS_EXTRA_INFO_2:
      "For a certificate which has not expired, the issuer of that certificate is responsible for maintaining something called a \"revocation list\". If a certificate is ever compromised, the issuer can revoke it by adding it to the revocation list, and then this certificate will no longer be trusted by your browser. Revocation status is not required to be maintained for expired certificates, so while this certificate used to be valid for the website you're visiting, at this point it is not possible to determine whether the certificate was compromised and subsequently revoked, or whether it remains secure. As such it is impossible to tell whether you're communicating with the legitimate web site, or whether the certificate was compromised and is now in the possession of an attacker with whom you are communicating. You should not proceed past this point.",
  EXPIRED_TITLE:
      "The site's security certificate has expired!",
  EXTRA_INFO_1:
      "When you connect to a secure website, the server hosting that site presents your browser with something called a \"certificate\" to verify its identity. This certificate contains identity information, such as the address of the website, which is verified by a third party that your computer trusts. By checking that the address in the certificate matches the address of the website, it is possible to verify that you are securely communicating with the website you intended, and not a third party (such as an attacker on your network).",
  EXTRA_INFO_TITLE:
      "Help me understand",
  INVALID_CERT_DETAILS:
      "A request failed because the server's certificate was invalid.",
  INVALID_CERT_TITLE:
      "Invalid Server Certificate",
  NOT_YET_VALID_DETAILS:
      "You attempted to reach <strong>$1</strong>, but the server presented a certificate that is not yet valid. No information is available to indicate whether that certificate can be trusted. {productName} cannot reliably guarantee that you are communicating with <strong>$2</strong> and not an attacker. You should ensure that your clock and time zone are set correctly on your computer. If they are not, you should correct any issues and refresh this page. If they are correct, you should not proceed.",
  NOT_YET_VALID_DETAILS_EXTRA_INFO_2:
      "Certificates have a validity period, much like any identity document (such as a passport) that you may have. The certificate presented to your browser is not yet valid. When a certificate is outside of its validity period, certain information about the status of the certificate (whether it has been revoked and should no longer be trusted) is not required to be maintained. As such, it is not possible to verify that this certificate is trustworthy. You should not proceed.",
  NOT_YET_VALID_TITLE:
      "The server's security certificate is not yet valid!",
  NO_REVOCATION_MECHANISM_DETAILS:
      "No revocation mechanism found in the server's certificate.",
  NO_REVOCATION_MECHANISM_TITLE:
      "No revocation mechanism found.",
  REVOKED_CERT_DETAILS:
      "You attempted to reach <strong>$1</strong>, but the certificate that the server presented has been revoked by its issuer. This means that the security credentials the server presented absolutely should not be trusted. You may be communicating with an attacker. You should not proceed.",
  REVOKED_CERT_EXTRA_INFO_2:
      "In this case, the certificate presented to your browser has been revoked by its issuer. This usually means that the integrity of this certificate has been compromised, and that the certificate should not be trusted. You absolutely should not proceed past this point.",
  REVOKED_CERT_TITLE:
      "The server's security certificate is revoked!",
  UNABLE_TO_CHECK_REVOCATION_DETAILS:
      "Unable to check whether the server's certificate was revoked.",
  UNABLE_TO_CHECK_REVOCATION_TITLE:
      "Failed to check revocation.",
  UNKNOWN_ERROR_DETAILS:
      "An unknown error has occurred.",
  UNKNOWN_ERROR_TITLE:
      "Unknown server certificate error",
  WEAK_SIGNATURE_ALGORITHM_DETAILS:
      "You attempted to reach <strong>$1</strong>, but the server presented a certificate signed using a weak signature algorithm. This means that the security credentials the server presented could have been forged, and the server may not be the server you expected (you may be communicating with an attacker). You should not proceed.",
  WEAK_SIGNATURE_ALGORITHM_EXTRA_INFO_2:
      "In this case, the server certificate or an intermediate CA certificate presented to your browser is signed using a weak signature algorithm such as RSA-MD2. Recent research by computer scientists showed the signature algorithm is weaker than previously believed, and the signature algorithm is rarely used by trustworthy websites today. This certificate could have been forged. You should not proceed past this point.",
  WEAK_SIGNATURE_ALGORITHM_TITLE:
      "The site's security certificate is signed using a weak signature algorithm!",
  SSL_BLOCKING_PAGE_EXIT:
      "Back to safety",
  SSL_BLOCKING_PAGE_PROCEED:
      "Proceed anyway",
  SSL_BLOCKING_PAGE_TITLE:
      "SSL Error",
  SSL_ERROR_PAGE_BACK:
      "Back",
  SSL_ERROR_PAGE_TITLE:
      "Security Error",
};
T.all(TEXTS);
