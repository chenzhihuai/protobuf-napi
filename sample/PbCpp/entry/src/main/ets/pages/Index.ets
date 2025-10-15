import { hilog } from '@kit.PerformanceAnalysisKit';
import { Example, Kind, setArenaEnabled, toJsonString } from 'library';
import systemDateTime from '@ohos.systemDateTime';
import { Example_Nested } from 'library';

@Entry
@Component
struct Index {
  @State message: string = 'Hello World';
  @State fontSize: string = "50fp";
  @State enableArena: boolean = true;
  randomStr: string = "generateRandomString(10000000)";

  build() {
    Column() {
      Button("Toggle arena state").onClick((_) => {
        this.enableArena = !this.enableArena;
        setArenaEnabled(this.enableArena);
      })
      Text(this.enableArena ? "enabled" : "disabled").fontSize("20fp")
      Text(this.message)
        .id('HelloWorld')
        .fontSize(this.fontSize)
        .fontWeight(FontWeight.Bold)
        .alignRules({
          center: { anchor: '__container__', align: VerticalAlign.Center },
          middle: { anchor: '__container__', align: HorizontalAlign.Center }
        })
        .onClick(() => {
          this.fontSize = "14fp";
          hilog.warn(0, "XXX", "....1");
          let start = systemDateTime.getTime(true);
          let nested = new Example_Nested({ name: "Alice" });
          let bytesArray: Uint8Array[] = [];
          bytesArray.push(new Uint8Array([1, 2, 3]))
          bytesArray.push(new Uint8Array([11, 22, 33]))
          let example = new Example({
            name: this.randomStr,
            i32: 9,
            i64: 99n,
            ui32: 999,
            ui64: 9999n,
            fi32: 99999,
            fi64: 999999n,
            sfi32: 9999999,
            sfi64: 99999999n,
            f32: 88.0,
            f64: 888.0,
            b: true,
            bin: encodeStringToUint8Array(this.randomStr),
            nested,
            kind: Kind.kind_first,
            strings: ["a", "b", "c"],
            bytess: bytesArray
          });
          // hilog.warn(0, "XXX", "....2");
          let bin = example.toBinary();
          let binSize = bin.length;
          // hilog.warn(0, "XXX", "....3");
          let temp = Example.fromBinary(bin);
          let end = systemDateTime.getTime(true);
          hilog.warn(0, "XXX", "....4");
          this.message = `cost: ${(end - start).toLocaleString("en-US")}ns`;
          this.message += "\ntemp.select = " + JSON.stringify(temp.select)
          temp.select = { case: "sX", value: "lumanman" };
          this.message += "\ntemp.select = " + JSON.stringify(temp.select)
          this.message += "\ntemp.kind = " + temp.kind;
          this.message += "\ntemp.kind == Kind.kind_first " + (temp.kind == Kind.kind_first);
          this.message += "\ntemp.kind === Kind.kind_first " + (temp.kind === Kind.kind_first);
          this.message += "\ntemp.strings = " + temp.strings.toString();
          this.message += "\ntemp.bytess = " + toStringX(temp.bytess);
          this.message += "\ntemp.nested.name = " + temp.nested?.name;
          this.message += '\nObject.keys(Kind) = ' + Object.keys(Kind);
          this.message += "\nJSON.stringfy(temp) = " + JSON.stringify(temp);
          this.message += "\nnew Example().nested = " + new Example().nested;
          let ex2: Example = example.clone()

          if (
            temp.name == example.name &&
              temp.i32 == example.i32 &&
              temp.i64 == example.i64 &&
              temp.ui32 == example.ui32 &&
              temp.ui64 == example.ui64 &&
              temp.fi32 == example.fi32 &&
              temp.fi64 == example.fi64 &&
              temp.sfi32 == example.sfi32 &&
              temp.sfi64 == example.sfi64 &&
              temp.f32 == example.f32 &&
              temp.f64 == example.f64 &&
              temp.b == example.b &&
              temp.nested?.name == example.nested?.name &&
            areEqual(temp.bin!, example.bin!)
          ) {
            this.message += "\nok" + "\n" + temp.name + "\n" + example.nested?.name;
            this.message += "\n" + toJsonString(temp)
            hilog.warn(0, "XXX", "....5");
          } else {
            this.message += "\n" + `error
            bin=${bin}
            binSize=${binSize}
            temp.name=${temp.name}
            temp.i32=${temp.i32}
            example.name=${example.name}
            example.i32=${example.i32}`;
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
    const idx = Math.floor(Math.random() * chars.length);
    result += chars.charAt(idx);
  }
  return result;
}

function encodeStringToUint8Array(str: string): Uint8Array {
  const array = new Uint8Array(str.length);
  for (let i = 0; i < str.length; i++) {
    array[i] = str.charCodeAt(i);
  }
  return array;
}

function areEqual(array1: Uint8Array, array2: Uint8Array): boolean {
  return array1.length === array2.length && array1.every((value, index) => value === array2[index]);
}

function toString(arr: Uint8Array): string {
  if (arr.length == 0) {
    return "[]";
  }
  let result = `[${arr[0]}`
  for (let index = 1; index < arr.length; index++) {
    result += `,${arr[index]}`;
  }
  return result + "]"
}

function toStringX(arr: Uint8Array[]): string {
  if (arr.length == 0) {
    return "[[]]";
  }
  let result = `[${toString(arr[0])}`
  for (let index = 1; index < arr.length; index++) {
    result += `,${toString(arr[index])}`;
  }
  return result + "]"
}
