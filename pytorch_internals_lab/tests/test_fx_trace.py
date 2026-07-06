from pytorch_internals_lab.fx_tools.trace_and_inspect import summarize_fx_graph, trace_model


def test_fx_trace_contains_expected_nodes():
    gm = trace_model(width=8)
    summary = summarize_fx_graph(gm)

    assert any(item["op"] == "placeholder" for item in summary)
    assert any("linear" in item["target"] for item in summary)
    assert any("relu" in item["target"] for item in summary)
    assert any("sigmoid" in item["target"] for item in summary)
