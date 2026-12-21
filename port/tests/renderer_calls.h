#pragma once

static void CheckRendererCalls(gpg::gal::Renderer& renderer, bool dx10, unsigned index) {
    auto target=renderer.GetHeadOutput(index).colors[0];
    auto owners=target.use_count();
    Check(owners>=2 && !renderer.TextureFromTarget(target));
    Check(target.use_count()==owners);
    renderer.Slot78();
    renderer.Slot7c();
    renderer.SlotDC(index,~index);
    gpg::gal::DrawIndexedContext draw{};
    renderer.SlotE8(draw,index,0,~index);
    if (dx10) {
        renderer.UnsetVertexBuffer(index);
        renderer.UnsetIndexBuffer();
    }
}
