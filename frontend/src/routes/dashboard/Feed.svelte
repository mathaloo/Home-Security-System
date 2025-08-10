<script lang="ts">
    import { onMount } from "svelte";
    import { Camera } from "$lib/camera";
    import * as Card from "$lib/components/ui/card/index";
    import { Root } from "$lib/components/ui/button";

    //

    let { camera } = $props();
    let src: string = $state("");

    //

    onMount(() => {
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

<div class="feed">
    <Card.Root>
        <Card.Header>
            <Card.Title>{camera.name}</Card.Title>
        </Card.Header>
        <Card.Content>
            <!-- svelte-ignore a11y_missing_attribute -->
            <img src={src}>
        </Card.Content>
        <Card.Footer>
        </Card.Footer>
    </Card.Root>
</div>


<style>
    .feed {
        display: inline-block;
    }

    div {
        margin-bottom: 20px; /* Adds 20px space below each div */
        margin: 20px;
    }
</style>