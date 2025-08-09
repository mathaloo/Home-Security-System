<script lang="ts">
    import { onMount } from "svelte";
    import { Camera } from "$lib/camera";

    //

    let { camera } = $props();
    let src: string = $state("");
    let canvasElement: HTMLCanvasElement;
    let ctx: CanvasRenderingContext2D | null;
    let decoder = new TextDecoder("utf-8");

    //

    onMount(() => {
        if (canvasElement) {
            ctx = canvasElement.getContext("2d");
        }

        console.log("I RAN")
        camera.ws!.onmessage = (evt: MessageEvent<string>) => {
            const object = JSON.parse(evt.data)
            const bytes = atob(object["data"]["frame"]);
            const byteNumbers = new Array(bytes.length);

            for (let i = 0; i != bytes.length; i++)
                byteNumbers[i] = bytes.charCodeAt(i);

            const byteArray = new Uint8Array(byteNumbers);
            const blob = new Blob([byteArray], { type: "image/jpeg" });
            const url = URL.createObjectURL(blob);
            src = url;
            setTimeout(() => URL.revokeObjectURL(url), 500);
        }
    })
</script>

<img src={src}>

<style>
    img {
        height: auto;
        width: auto;
    }
</style>