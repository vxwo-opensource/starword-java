package tester;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Order;
import org.junit.jupiter.api.Test;
import org.vxwo.free.starword.StarJsonEngine;
import org.vxwo.free.starword.StarJsonOptions;
import org.vxwo.free.starword.StarMethod;
import org.vxwo.free.starword.StarStrategy;

public class StarJsonEngineTest {
    private static final String[] keywords = new String[] {"phone", "mobile"};
    private static final String[] emailKeywords = new String[] {"email"};

    private StarJsonEngine getDefaultEngine() {
        return StarJsonEngine.create(new StarJsonOptions(false, new StarMethod(2, 2)), keywords,
                new StarStrategy[] {new StarStrategy(new StarMethod(1, 1, '@'), emailKeywords)});
    }

    @Test
    @Order(1000)
    void testStarJsonIgnore() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"number\":\"12345678\"}";
        String target = "{\"number\":\"12345678\"}";
        Assertions.assertEquals(target, starEngine.process(source));

        String source1 = "{\"PhonE\":\"12345678\"}";
        String target1 = "{\"PhonE\":\"12345678\"}";
        Assertions.assertEquals(target1, starEngine.process(source1));
    }

    @Test
    @Order(1001)
    void testStarJsonSimple() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"12345678\"}";
        String target = "{\"phone\":\"12****78\"}";
        Assertions.assertEquals(target, starEngine.process(source));

        String source1 = "{\"email\":\"12345678@hello\"}";
        String target1 = "{\"email\":\"1******8@hello\"}";
        Assertions.assertEquals(target1, starEngine.process(source1));
    }

    @Test
    @Order(1002)
    void testStarJsonEmpty() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"\"}";
        String target = "{\"phone\":\"\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1003)
    void testStarJsonSymbol() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\": null, \"num\": 1}";
        String target = "{\"phone\": null, \"num\": 1}";
        Assertions.assertEquals(target, starEngine.process(source));

        String source1 = "{\"phone\": true, \"mobile\": false}";
        String target1 = "{\"phone\": true, \"mobile\": false}";
        Assertions.assertEquals(target1, starEngine.process(source1));

        String source2 = "{\"phone\": \"null\"}";
        String target2 = "{\"phone\": \"nu**\"}";
        Assertions.assertEquals(target2, starEngine.process(source2));
    }

    @Test
    @Order(1011)
    void testStarJsonNoKey() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"cctv\":\"123\"}";
        Assertions.assertEquals(source, starEngine.process(source));
    }

    @Test
    @Order(1012)
    void testStarJsonNoKeyEnd() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone,\"mobile\":\"12345678\"}";
        String target = "{\"phone,\"mobile\":\"12****78\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1021)
    void testStarJsonNoValue() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\",\"mobile\":\"12345678\"}";
        String target = "{\"phone\",\"mobile\":\"12****78\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1022)
    void testStarJsonIgnoreValue() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":  12345678,\"mobile\":\"12345678\"}";
        String target = "{\"phone\":  12345678,\"mobile\":\"12****78\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1023)
    void testStarJsonMutipleValue() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"12345678\",\"mobile\":\"12345678\"}";
        String target = "{\"phone\":\"12****78\",\"mobile\":\"12****78\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1031)
    void testStarJsonLevel() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":{\"mobile\":\"12345678\"}}";
        String target = "{\"phone\":{\"mobile\":\"12****78\"}}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1032)
    void testStarJsonInline() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\": {\\\"phone\\\": \\\"12345678\\\"}}";
        String target = "{\"phone\": {\\\"phone\\\": \\\"12****78\\\"}}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1041)
    void testStarJsonEscapeDoubleQuoteFirst() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"\\\"12345678\"}";
        String target = "{\"phone\":\"\\\"******78\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1042)
    void testStarJsonEscapeDoubleQuoteMiddle() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"12345\\\"678\"}";
        String target = "{\"phone\":\"12******78\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1043)
    void testStarJsonEscapeDoubleQuoteEnd() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"12345678\\\"\"}";
        String target = "{\"phone\":\"12******\\\"\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1051)
    void testStarJsonEscapeBackSlashOnEnd() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"12345678\\\\\"}";
        String target = "{\"phone\":\"12******\\\\\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1052)
    void testStarJsonEscapeBackSlashOnly() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":\"\\\\\\\\\\\\\"}";
        String target = "{\"phone\":\"\\\\**\\\\\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1061)
    void testStarJsonArray() {
        StarJsonEngine starEngine = getDefaultEngine();

        String source = "{\"phone\":[\"12345678\"]}";
        String target = "{\"phone\":[\"12****78\"]}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2000)
    void testStarJsonNoBorder() {
        StarJsonEngine starEngine =
                StarJsonEngine.create(new StarJsonOptions(false, new StarMethod(0, 0)), keywords);

        String source = "{\"phone\":\"12345678\"}";
        String target = "{\"phone\":\"********\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2001)
    void testStarJsonIgnoreCase() {
        StarJsonEngine starEngine =
                StarJsonEngine.create(new StarJsonOptions(true, new StarMethod(0, 0)), keywords);

        String source = "{\"PhonE\":\"12345678\"}";
        String target = "{\"PhonE\":\"********\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2002)
    void testStarJsonIgnoreCaseLeft1() {
        StarJsonEngine starEngine =
                StarJsonEngine.create(new StarJsonOptions(true, new StarMethod(1, 0)), keywords);

        String source = "{\"PhonE\":\"12345678\"}";
        String target = "{\"PhonE\":\"1*******\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2003)
    void testStarJsonIgnoreCaseRight1() {
        StarJsonEngine starEngine =
                StarJsonEngine.create(new StarJsonOptions(true, new StarMethod(0, 1)), keywords);

        String source = "{\"PhonE\":\"12345678\"}";
        String target = "{\"PhonE\":\"*******8\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(3000)
    void testStarJsonSurrogateNoBorder() {
        StarJsonEngine starEngine =
                StarJsonEngine.create(new StarJsonOptions(false, new StarMethod(0, 0)), keywords);

        String source = "{\"phone\":\"𝄞𝄞𝄞𝄞𝄞\"}";
        String target = "{\"phone\":\"**********\"}";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(4000)
    void testStarJsonKeywordTooLong() {
        String longKeyword = new String(new char[512]).replace('\0', 'a');
        Assertions.assertThrows(IllegalArgumentException.class,
                () -> StarJsonEngine.create(new StarJsonOptions(false, new StarMethod(2, 2)),
                        new String[] {longKeyword}));
    }
}
