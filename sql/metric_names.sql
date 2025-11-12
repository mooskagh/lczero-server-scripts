-- Metric name enum type
CREATE TYPE metric_name AS ENUM (
    'root_q', 'best_q', 'orig_q', 'played_q',
    'root_d', 'best_d', 'orig_d', 'played_d',
    'root_m', 'best_m', 'orig_m', 'played_m',
    'policy_kld',
    'q_diff', 'q_adiff', 'q_pdiff',
    'd_diff', 'd_adiff', 'd_pdiff',
    'm_diff', 'm_adiff', 'm_pdiff',
    'root_aq', 'best_aq', 'orig_aq', 'played_aq'
);

-- Reference table for metric descriptions
CREATE TABLE metric_names (
    name metric_name PRIMARY KEY,
    description TEXT NOT NULL
);

COPY metric_names FROM stdin;
root_q	root_q
best_q	best_q
orig_q	orig_q
played_q	played_q
root_d	root_d
best_d	best_d
orig_d	orig_d
played_d	played_d
root_m	root_m
best_m	best_m
orig_m	orig_m
played_m	played_m
policy_kld	policy_kld
q_diff	best_q - orig_q
q_adiff	abs(best_q - orig_q)
q_pdiff	best_q - played_q
d_diff	best_d - orig_d
d_adiff	abs(best_d - orig_d)
d_pdiff	best_d - played_d
m_diff	best_m - orig_m
m_adiff	abs(best_m - orig_m)
m_pdiff	best_m - played_m
root_aq	abs(root_q)
best_aq	abs(best_q)
orig_aq	abs(orig_q)
played_aq	abs(played_q)
\.
