#ifndef ENGINE_APPX_ARCHIVE1412_H
#define ENGINE_APPX_ARCHIVE1412_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const uint8_t *data;
    size_t start, cursor, end;
    unsigned remaining;
} appx_archive1412;

typedef struct {
    const uint8_t *compressed;
    size_t compressed_bytes, bytes;
    uint32_t crc;
    unsigned method;
    char name[208];
} appx_member1412;

int appx_open1412(appx_archive1412 *archive, const void *data, size_t bytes);
int appx_next1412(appx_archive1412 *archive, appx_member1412 *member);
int appx_member_payload1412(const appx_member1412 *member);
int appx_extract1412(const appx_member1412 *member, void *output, size_t capacity);

/* Verify one named unpacked payload against the package's block map. */
int appx_verify_member1412(const void *xml, size_t xml_bytes, const char *name,
                           const void *payload, size_t payload_bytes);

typedef struct {
    char name[51], publisher[256];
    uint16_t version[4];
} appx_identity1412;

typedef struct {
    appx_identity1412 identity;
    char code[39], executable[208];
} appx_desktop1412;

/* Read the standalone desktop entry point and derive its stable bundle ID. */
int appx_read_desktop1412(const void *xml, size_t bytes, appx_desktop1412 *desktop);

/* Read the identity of an x64 AppX or MSIX application package. */
int appx_read_identity1412(const void *xml, size_t bytes, appx_identity1412 *identity);

/* Validate archive structure, identity, and payload integrity before staging.
 * Scratch buffers must be distinct and large enough for the unpacked block map
 * and largest payload respectively. Publisher authenticity is a separate gate. */
int appx_verify_package1412(const void *data, size_t bytes,
                            void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                            appx_identity1412 *identity);

#define APPX_DEPENDENCY_LIMIT1412 8
typedef struct {
    unsigned count, framework;
    appx_identity1412 packages[APPX_DEPENDENCY_LIMIT1412];
} appx_dependencies1412;

int appx_identity_code1412(const appx_identity1412 *identity, char code[39]);

int appx_read_dependencies1412(const void *xml, size_t bytes, appx_identity1412 *identity,
                            appx_dependencies1412 *dependencies);

int appx_verify_dependencies1412(const void *data, size_t bytes,
                                 void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                                 appx_identity1412 *identity, appx_dependencies1412 *dependencies);

/* Match a verified x64 framework against a package's declared requirement. */
int appx_framework_matches1412(const appx_identity1412 *requirement,
                               const appx_identity1412 *candidate,
                               const appx_dependencies1412 *candidate_manifest);

/* Bind the authenticated APPX digest table to the package records and footprint.
 * The caller is responsible for authenticating the digest table. */
int appx_verify_signed_records1412(const void *data, size_t bytes,
                                   const void *digests, size_t digest_bytes,
                                   void *scratch, size_t capacity);

typedef struct {
    appx_desktop1412 desktop;
    unsigned files;
    uint64_t payload_bytes;
} appx_install_plan1412;

int appx_plan_framework1412(const void *data, size_t bytes,
                            void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                            appx_install_plan1412 *plan);

int appx_plan_desktop_chain1412(const void *data, size_t bytes,
                               void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                               appx_install_plan1412 *plan);

/* Verify the package and calculate the private desktop deployment's file shape. */
int appx_plan_desktop1412(const void *data, size_t bytes,
                          void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                          appx_install_plan1412 *plan);

typedef struct {
    const uint8_t *digest_table, *signed_content, *signers, *certificates;
    size_t digest_bytes, content_bytes, signer_bytes, certificate_bytes;
} appx_signature1412;

/* Parse the SignTool PKCX envelope. Returned views borrow the input buffer. */
int appx_read_signature1412(const void *p7x, size_t bytes, appx_signature1412 *signature);

typedef struct {
    const uint8_t *issuer_and_serial, *rsa_signature;
    size_t issuer_and_serial_bytes, rsa_signature_bytes;
    uint8_t attributes_sha256[32];
} appx_signer1412;

/* Verify the signed attribute binding and return the RSA verification inputs. */
int appx_read_signer1412(const appx_signature1412 *signature, appx_signer1412 *signer);

/* Verify RSA using the embedded certificate selected by issuer and serial.
 * On success the returned certificate view borrows the PKCX input buffer. */
int appx_verify_rsa1412(const appx_signature1412 *signature,
                        const uint8_t **certificate, size_t *certificate_bytes);

/* Return 1 for a matching publisher signature, 0 for an unsigned package,
 * or -1 for an invalid or unsupported signature. This checks key possession;
 * certificate trust and time policy are enforced separately. */
int appx_check_signature1412(const void *data, size_t bytes, const char *publisher,
                              void *envelope, size_t envelope_capacity,
                              void *scratch, size_t capacity);

/* The policy variant returns 2 if an authenticated publisher matches a policy
 * fingerprint and its leaf is usable for code signing at the supplied time. */
int appx_check_signature_policy1412(const void *data, size_t bytes, const char *publisher,
                                     void *envelope, size_t envelope_capacity,
                                     void *scratch, size_t capacity,
                                     const uint8_t (*pins)[32], size_t pin_count, uint64_t utc);

/* Check a verified leaf against a trusted SHA-256 certificate fingerprint
 * and UTC time in YYYYMMDDhhmmss form, with code-signing certificate usage. */
int appx_trust_leaf1412(const void *certificate, size_t bytes,
                        const uint8_t fingerprint[32], uint64_t utc);

#endif
