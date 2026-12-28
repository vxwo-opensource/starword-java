package tester;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Order;
import org.junit.jupiter.api.Test;
import org.vxwo.free.starword.StarTextEngine;
import org.vxwo.free.starword.StarTextOptions;

public class StarTextEngineTest {
    private static final String[] keywords = new String[] {"phone", "mobile", "𝄞𝄞𝄞𝄞𝄞"};

    private StarTextEngine getDefaultEngine() {
        return StarTextEngine.create(new StarTextOptions(false, 1, 1), keywords);
    }

    @Test
    @Order(1000)
    void testStarTextIgnore() {
        StarTextEngine starEngine = getDefaultEngine();

        String source = "i have a number";
        String target = "i have a number";
        Assertions.assertEquals(target, starEngine.process(source));

        String source1 = "i have a PhonE";
        String target1 = "i have a PhonE";
        Assertions.assertEquals(target1, starEngine.process(source1));
    }

    @Test
    @Order(1001)
    void testStarTextSimple() {
        StarTextEngine starEngine = getDefaultEngine();

        String source = "i have a phone";
        String target = "i have a p***e";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(1002)
    void testStarTextMuiltple() {
        StarTextEngine starEngine = getDefaultEngine();

        String source = "i have a phone, mobile, phone2, mobile2";
        String target = "i have a p***e, m****e, p***e2, m****e2";
        Assertions.assertEquals(target, starEngine.process(source));
    }


    @Test
    @Order(2000)
    void testStarTextNoBorder() {
        StarTextEngine starEngine = StarTextEngine.create(new StarTextOptions(false, 0, 0), keywords);

        String source = "i have a phone";
        String target = "i have a *****";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2001)
    void testStarTextIgnoreCase() {
        StarTextEngine starEngine = StarTextEngine.create(new StarTextOptions(true, 0, 0), keywords);

        String source = "i have a PhoNe";
        String target = "i have a *****";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2002)
    void testStarTextIgnoreCaseLeft1() {
        StarTextEngine starEngine = StarTextEngine.create(new StarTextOptions(true, 1, 0), keywords);

        String source = "i have a PhoNe";
        String target = "i have a P****";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(2003)
    void testStarTextIgnoreCaseRight1() {
        StarTextEngine starEngine = StarTextEngine.create(new StarTextOptions(true, 0, 1), keywords);

        String source = "i have a PhoNe";
        String target = "i have a ****e";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(3000)
    void testStarTextSurrogateNoBorder() {
        StarTextEngine starEngine = StarTextEngine.create(new StarTextOptions(false, 0, 0), keywords);

        String source = "i have a 𝄞𝄞𝄞𝄞𝄞";
        String target = "i have a **********";
        Assertions.assertEquals(target, starEngine.process(source));
    }

    @Test
    @Order(4000)
    void testStarTextKeywordTooLong() {
        String longKeyword = new String(new char[513]).replace('\0', 'a');
        Assertions.assertThrows(IllegalArgumentException.class,
                () -> StarTextEngine.create(new StarTextOptions(false, 0, 0),
                        new String[] {longKeyword}));
    }

}
