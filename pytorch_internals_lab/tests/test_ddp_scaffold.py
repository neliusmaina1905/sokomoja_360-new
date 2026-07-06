from pytorch_internals_lab.distributed.ddp_scaffold import run_single_step_ddp_demo


def test_single_process_ddp_scaffold_runs():
    loss = run_single_step_ddp_demo()
    assert isinstance(loss, float)
    assert loss >= 0.0
