SELECT
    "time" AS "time",
    le_value AS "value",
    CAST(percentile AS TEXT)
FROM
    policy_entropy
WHERE
    percentile IS NOT NULL
    AND run in ('$run')
    AND $__timeFilter(time)
ORDER BY
    time