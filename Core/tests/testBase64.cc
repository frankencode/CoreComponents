/*
 * Copyright (C) 2021 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/Base64>
#include <cc/testing>

int main(int argc, char* argv[])
{
    using namespace cc;

    TestCase {
        "Base64ShortStrings",
        []{
            {
                CC_CHECK(fromBase64("TWFu") == "Man");
                CC_CHECK(base64("Man") == "TWFu");
            }
            {
                CC_CHECK(fromBase64("SGVsbG8gd29ybGQ=") == "Hello world");
                CC_CHECK(base64("Hello world") == "SGVsbG8gd29ybGQ=");
            }

            CC_CHECK(base64("") == "");
            CC_CHECK(fromBase64("") == "");
        }
    };

    TestCase {
        "Base64_RFC4648",
        []{
            CC_CHECK_EQUALS(base64(String{""}), String{""});
            CC_CHECK_EQUALS(base64(String{"f"}), String{"Zg=="});
            CC_CHECK_EQUALS(base64(String{"fo"}), String{"Zm8="});
            CC_CHECK_EQUALS(base64(String{"foo"}), String{"Zm9v"});
            CC_CHECK_EQUALS(base64(String{"foob"}), String{"Zm9vYg=="});
            CC_CHECK_EQUALS(base64(String{"fooba"}), String{"Zm9vYmE="});
            CC_CHECK_EQUALS(base64(String{"foobar"}), String{"Zm9vYmFy"});

            CC_CHECK_EQUALS(fromBase64(String{""}), String{""});
            CC_CHECK_EQUALS(fromBase64(String{"Zg=="}), String{"f"});
            CC_CHECK_EQUALS(fromBase64(String{"Zm8="}), String{"fo"});
            CC_CHECK_EQUALS(fromBase64(String{"Zm9v"}), String{"foo"});
            CC_CHECK_EQUALS(fromBase64(String{"Zm9vYg=="}), String{"foob"});
            CC_CHECK_EQUALS(fromBase64(String{"Zm9vYmE="}), String{"fooba"});
            CC_CHECK_EQUALS(fromBase64(String{"Zm9vYmFy"}), String{"foobar"});
        }
    };

    TestCase {
        "Base64_NoPadding",
        []{
            using A = Base64::Alphabet;
            using P = Base64::Padding;

            // With Padding::None the encoder must not emit any '=' characters.
            // The buffer it writes into is sized by encodedSize(), so an
            // oversized allocation would silently surface as '=' padding here.
            CC_CHECK_EQUALS(Base64::encode(String{""}, A::UrlSafe, P::None), String{""});
            CC_CHECK_EQUALS(Base64::encode(String{"f"}, A::UrlSafe, P::None), String{"Zg"});
            CC_CHECK_EQUALS(Base64::encode(String{"fo"}, A::UrlSafe, P::None), String{"Zm8"});
            CC_CHECK_EQUALS(Base64::encode(String{"foo"}, A::UrlSafe, P::None), String{"Zm9v"});
            CC_CHECK_EQUALS(Base64::encode(String{"foob"}, A::UrlSafe, P::None), String{"Zm9vYg"});
            CC_CHECK_EQUALS(Base64::encode(String{"fooba"}, A::UrlSafe, P::None), String{"Zm9vYmE"});
            CC_CHECK_EQUALS(Base64::encode(String{"foobar"}, A::UrlSafe, P::None), String{"Zm9vYmFy"});

            // Characters 62 and 63 use the url-safe alphabet
            CC_CHECK_EQUALS(Base64::encode(String{"\xfb\xff"}, A::UrlSafe, P::None), String{"-_8"});

            // Round trip through the unpadded url-safe interface
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{""})), String{""});
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{"f"})), String{"f"});
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{"fo"})), String{"fo"});
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{"foo"})), String{"foo"});
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{"foob"})), String{"foob"});
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{"fooba"})), String{"fooba"});
            CC_CHECK_EQUALS(fromBase64(base64UrlSafe(String{"foobar"})), String{"foobar"});
        }
    };

    TestCase {
        "Base64_Sizes",
        []{
            using P = Base64::Padding;

            // Mime padding rounds every group of up to 3 bytes up to 4 characters
            CC_CHECK(Base64::encodedSize(String{""}, P::Mime) == 0);
            CC_CHECK(Base64::encodedSize(String{"f"}, P::Mime) == 4);
            CC_CHECK(Base64::encodedSize(String{"fo"}, P::Mime) == 4);
            CC_CHECK(Base64::encodedSize(String{"foo"}, P::Mime) == 4);
            CC_CHECK(Base64::encodedSize(String{"foob"}, P::Mime) == 8);
            CC_CHECK(Base64::encodedSize(String{"fooba"}, P::Mime) == 8);
            CC_CHECK(Base64::encodedSize(String{"foobar"}, P::Mime) == 8);
            CC_CHECK(Base64::encodedSize(String{"foobazqux"}, P::Mime) == 12);

            // Unpadded: exactly ceil(4n/3) characters, counting the partial
            // group of the trailing 1 or 2 bytes
            CC_CHECK(Base64::encodedSize(String{""}, P::None) == 0);
            CC_CHECK(Base64::encodedSize(String{"f"}, P::None) == 2);
            CC_CHECK(Base64::encodedSize(String{"fo"}, P::None) == 3);
            CC_CHECK(Base64::encodedSize(String{"foo"}, P::None) == 4);
            CC_CHECK(Base64::encodedSize(String{"foob"}, P::None) == 6);
            CC_CHECK(Base64::encodedSize(String{"fooba"}, P::None) == 7);
            CC_CHECK(Base64::encodedSize(String{"foobar"}, P::None) == 8);
            CC_CHECK(Base64::encodedSize(String{"foobazqux"}, P::None) == 12);

            // Auto resolves to the padded size, whichever alphabet is chosen
            CC_CHECK(Base64::encodedSize(String{"foo"}, P::Auto) == Base64::encodedSize(String{"foo"}, P::Mime));
            CC_CHECK(Base64::encodedSize(String{"f"}, P::Auto) == Base64::encodedSize(String{"f"}, P::Mime));

            // The size must match what the encoder actually produces,
            // otherwise encode() either truncates or emits stray '=' padding
            for (const char *s: {"", "f", "fo", "foo", "foob", "fooba", "foobar"}) {
                const String text { s };
                CC_CHECK(Base64::encode(text, Base64::Alphabet::Mime, P::Mime).count() == Base64::encodedSize(text, P::Mime));
                CC_CHECK(Base64::encode(text, Base64::Alphabet::UrlSafe, P::None).count() == Base64::encodedSize(text, P::None));
            }

            // Decoded size: trailing '=' is stripped, the remaining bits floor to whole bytes
            CC_CHECK(Base64::decodedSize(String{""}) == 0);
            CC_CHECK(Base64::decodedSize(String{"Zg=="}) == 1);
            CC_CHECK(Base64::decodedSize(String{"Zg"}) == 1);
            CC_CHECK(Base64::decodedSize(String{"Zm8="}) == 2);
            CC_CHECK(Base64::decodedSize(String{"Zm8"}) == 2);
            CC_CHECK(Base64::decodedSize(String{"Zm9v"}) == 3);
            CC_CHECK(Base64::decodedSize(String{"Zm9vYg=="}) == 4);
            CC_CHECK(Base64::decodedSize(String{"Zm9vYg"}) == 4);
        }
    };

    return TestSuite{argc, argv}.run();
}
