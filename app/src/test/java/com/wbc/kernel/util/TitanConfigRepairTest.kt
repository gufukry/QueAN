package com.wbc.kernel.util

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class TitanConfigRepairTest {
    @Test
    fun repairsOnlyTheLegacyDriverFlagCommaDefect() {
        val malformed = """
            {
              "native": {
                "driver": {
                  "enableTouch": true
                  "enableGyro": false
                }
              }
            }
        """.trimIndent()

        val expected = malformed.replace(
            "\"enableTouch\": true\n      \"enableGyro\"",
            "\"enableTouch\": true,\n      \"enableGyro\"",
        )
        assertEquals(expected, repairKnownNativeDriverFlagComma(malformed))
    }

    @Test
    fun leavesValidJsonUntouched() {
        val valid = """{"enableTouch":true,"enableGyro":false}"""
        assertNull(repairKnownNativeDriverFlagComma(valid))
    }

    @Test
    fun refusesAmbiguousMultipleRepairs() {
        val malformedPair = """
            {"enableTouch":true
             "enableGyro":false,
             "nested":{"enableTouch":false
             "enableGyro":true}}
        """.trimIndent()
        assertNull(repairKnownNativeDriverFlagComma(malformedPair))
    }
}