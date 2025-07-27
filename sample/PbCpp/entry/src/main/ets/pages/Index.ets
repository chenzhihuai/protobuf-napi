import { hilog } from '@kit.PerformanceAnalysisKit';
import { Example } from 'library';
import systemDateTime from '@ohos.systemDateTime';

@Entry
@Component
struct Index {
  @State message: string = 'Hello World';
  @State fontSize: string = "50fp";
  randomStr: string = generateRandomString(10000000);

  build() {
    RelativeContainer() {
      Text(this.message)
        .id('HelloWorld')
        .fontSize(this.fontSize)
        .fontWeight(FontWeight.Bold)
        .alignRules({
          center: { anchor: '__container__', align: VerticalAlign.Center },
          middle: { anchor: '__container__', align: HorizontalAlign.Center }
        })
        .onClick(() => {
          hilog.warn(0, "XXX", "....1");
          let start = systemDateTime.getTime(true);
          let example = new Example(this.randomStr, 999);
          // hilog.warn(0, "XXX", "....2");
          let bin = example.toBinary();
          let binSize = bin.length;
          // hilog.warn(0, "XXX", "....3");
          let temp = Example.fromBinary(bin);
          let end = systemDateTime.getTime(true);
          hilog.warn(0, "XXX", "....4");
          if (temp.name === example.name && temp.id == example.id) {
            hilog.warn(0, "XXX", "....5");
            this.message = `ok, cost: ${end-start}ns`;
          } else {
            this.fontSize = "16fp";
            this.message = `error
            bin=${bin}
            binSize=${binSize}
            temp.name=${temp.name}
            temp.id=${temp.id}
            example.name=${example.name}
            example.id=${example.id}`;
          }
        })
    }
    .height('100%')
    .width('100%')
  }
}
function generateRandomString(length: number): string {
  const chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789`-=[]\\;',./~!@#$%^&*()_+{}|:\"<>?";
  let result = '';
  for (let i = 0; i < length; i++) {
    const idx = Math.floor(Math.random()*chars.length);
    result += chars.charAt(idx);
  }
  return result;
}